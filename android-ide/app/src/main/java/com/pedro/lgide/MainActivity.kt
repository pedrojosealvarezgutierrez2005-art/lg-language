package com.pedro.lgide

import android.app.Activity
import android.app.AlertDialog
import android.graphics.Color
import android.graphics.Typeface
import android.os.Bundle
import android.text.InputType
import android.view.Gravity
import android.view.View
import android.view.ViewGroup
import android.view.inputmethod.EditorInfo
import android.widget.Button
import android.widget.EditText
import android.widget.HorizontalScrollView
import android.widget.LinearLayout
import android.widget.ScrollView
import android.widget.TextView
import java.io.File
import kotlin.concurrent.thread

class MainActivity : Activity() {
    private lateinit var carpeta: File
    private lateinit var titulo: TextView
    private lateinit var editor: EditText
    private lateinit var salida: TextView
    private lateinit var scrollSalida: ScrollView
    private lateinit var entrada: EditText
    private var actual: File? = null
    @Volatile private var proceso: Process? = null

    override fun onCreate(savedInstanceState: Bundle?) {
        super.onCreate(savedInstanceState)
        carpeta = File(filesDir, "proyectos").also { it.mkdirs() }
        copiarEjemplos()
        construirUI()
        abrir(File(carpeta, "demo16.lg").takeIf { it.exists() } ?: primerArchivo())
    }

    override fun onPause() {
        super.onPause()
        guardar()
    }

    override fun onDestroy() {
        super.onDestroy()
        proceso?.destroy()
    }

    private fun dp(v: Int): Int = (v * resources.displayMetrics.density).toInt()

    private fun copiarEjemplos() {
        val nombres = assets.list("ejemplos") ?: return
        for (n in nombres) {
            val destino = File(carpeta, n)
            if (!destino.exists()) {
                assets.open("ejemplos/$n").use { i -> destino.outputStream().use { o -> i.copyTo(o) } }
            }
        }
    }

    private fun archivos(): List<File> =
        (carpeta.listFiles()?.filter { it.extension == "lg" } ?: emptyList()).sortedBy { it.name }

    private fun primerArchivo(): File =
        archivos().firstOrNull()
            ?: File(carpeta, "nuevo.lg").also { it.writeText("imprimir \"Hola desde LG\"\n") }

    private fun boton(texto: String, accion: () -> Unit): Button {
        val b = Button(this)
        b.text = texto
        b.isAllCaps = false
        b.minWidth = 0
        b.minimumWidth = 0
        b.setOnClickListener { accion() }
        return b
    }

    private fun construirUI() {
        val mp = ViewGroup.LayoutParams.MATCH_PARENT
        val wc = ViewGroup.LayoutParams.WRAP_CONTENT

        val raiz = LinearLayout(this)
        raiz.orientation = LinearLayout.VERTICAL
        raiz.setBackgroundColor(Color.parseColor("#1e1e1e"))

        // Barra superior
        titulo = TextView(this)
        titulo.setTextColor(Color.WHITE)
        titulo.textSize = 16f
        titulo.maxLines = 1
        titulo.setPadding(dp(12), 0, dp(8), 0)
        val barra = LinearLayout(this)
        barra.orientation = LinearLayout.HORIZONTAL
        barra.gravity = Gravity.CENTER_VERTICAL
        barra.addView(titulo, LinearLayout.LayoutParams(0, wc, 1f))
        barra.addView(boton("▶") { ejecutar() })
        barra.addView(boton("■") { parar() })
        barra.addView(boton("💾") { guardar(); aviso("Guardado") })
        barra.addView(boton("📂") { elegir() })
        barra.addView(boton("＋") { nuevo() })
        raiz.addView(barra, LinearLayout.LayoutParams(mp, wc))

        // Teclas utiles para programar en el telefono
        val teclas = LinearLayout(this)
        teclas.orientation = LinearLayout.HORIZONTAL
        for (t in listOf("\"", "(", ")", "[", "]", "{", "}", "=", "#", ",", ":", "    ")) {
            teclas.addView(boton(if (t.isBlank()) "⇥" else t) { insertar(t) })
        }
        val scrollTeclas = HorizontalScrollView(this)
        scrollTeclas.addView(teclas)
        raiz.addView(scrollTeclas, LinearLayout.LayoutParams(mp, wc))

        // Editor
        editor = EditText(this)
        editor.typeface = Typeface.MONOSPACE
        editor.textSize = 14f
        editor.setTextColor(Color.parseColor("#d4d4d4"))
        editor.setBackgroundColor(Color.parseColor("#1e1e1e"))
        editor.gravity = Gravity.TOP or Gravity.START
        editor.inputType = InputType.TYPE_CLASS_TEXT or
            InputType.TYPE_TEXT_FLAG_MULTI_LINE or
            InputType.TYPE_TEXT_FLAG_NO_SUGGESTIONS
        editor.setHorizontallyScrolling(true)
        editor.setPadding(dp(12), dp(8), dp(12), dp(8))
        raiz.addView(editor, LinearLayout.LayoutParams(mp, 0, 3f))

        // Salida
        salida = TextView(this)
        salida.typeface = Typeface.MONOSPACE
        salida.textSize = 13f
        salida.setTextColor(Color.parseColor("#9cdcfe"))
        salida.setPadding(dp(12), dp(8), dp(12), dp(8))
        scrollSalida = ScrollView(this)
        scrollSalida.setBackgroundColor(Color.parseColor("#111111"))
        scrollSalida.addView(salida)
        raiz.addView(scrollSalida, LinearLayout.LayoutParams(mp, 0, 2f))

        // Entrada para la instruccion "leer"
        entrada = EditText(this)
        entrada.hint = "Entrada para 'leer'"
        entrada.setTextColor(Color.WHITE)
        entrada.setHintTextColor(Color.GRAY)
        entrada.isSingleLine = true
        entrada.imeOptions = EditorInfo.IME_ACTION_SEND
        entrada.setOnEditorActionListener { _, _, _ -> enviar(); true }
        val filaEntrada = LinearLayout(this)
        filaEntrada.orientation = LinearLayout.HORIZONTAL
        filaEntrada.addView(entrada, LinearLayout.LayoutParams(0, wc, 1f))
        filaEntrada.addView(boton("Enviar") { enviar() })
        raiz.addView(filaEntrada, LinearLayout.LayoutParams(mp, wc))

        setContentView(raiz)
    }

    private fun aviso(t: String) {
        android.widget.Toast.makeText(this, t, android.widget.Toast.LENGTH_SHORT).show()
    }

    private fun insertar(s: String) {
        val a = editor.selectionStart.coerceAtLeast(0)
        val b = editor.selectionEnd.coerceAtLeast(0)
        editor.text.replace(minOf(a, b), maxOf(a, b), s)
    }

    private fun guardar() {
        actual?.writeText(editor.text.toString())
    }

    private fun abrir(f: File) {
        guardar()
        actual = f
        editor.setText(f.readText())
        titulo.text = f.name
    }

    private fun agregar(s: String) {
        salida.append(s)
        if (salida.length() > 200000) {
            salida.text = salida.text.toString().takeLast(100000)
        }
        scrollSalida.post { scrollSalida.fullScroll(View.FOCUS_DOWN) }
    }

    private fun ejecutar() {
        val f = actual ?: return
        guardar()
        parar()
        salida.text = ""
        val exe = File(applicationInfo.nativeLibraryDir, "liblg.so")
        if (!exe.exists()) {
            agregar("No se encontro el motor LG en ${exe.path}\n")
            return
        }
        val p = try {
            ProcessBuilder(exe.path, f.name).directory(carpeta).redirectErrorStream(true).start()
        } catch (e: Exception) {
            agregar("No se pudo iniciar: ${e.message}\n")
            return
        }
        proceso = p
        thread {
            val lector = p.inputStream.bufferedReader()
            val buf = CharArray(2048)
            while (true) {
                val n = lector.read(buf)
                if (n < 0) break
                val texto = String(buf, 0, n)
                runOnUiThread { agregar(texto) }
            }
            val codigo = p.waitFor()
            runOnUiThread {
                if (proceso === p) {
                    agregar("\n[fin, codigo $codigo]\n")
                    proceso = null
                }
            }
        }
    }

    private fun parar() {
        val p = proceso ?: return
        proceso = null
        p.destroy()
        agregar("\n[detenido]\n")
    }

    private fun enviar() {
        val p = proceso ?: return
        val linea = entrada.text.toString()
        entrada.setText("")
        agregar(linea + "\n")
        thread {
            try {
                p.outputStream.write((linea + "\n").toByteArray())
                p.outputStream.flush()
            } catch (e: Exception) {
            }
        }
    }

    private fun nuevo() {
        val campo = EditText(this)
        campo.hint = "nombre"
        campo.isSingleLine = true
        AlertDialog.Builder(this)
            .setTitle("Nuevo archivo")
            .setView(campo)
            .setPositiveButton("Crear") { _, _ ->
                var n = campo.text.toString().trim().replace(Regex("[^A-Za-z0-9_.-]"), "_")
                if (n.isNotEmpty()) {
                    if (!n.endsWith(".lg")) n += ".lg"
                    val f = File(carpeta, n)
                    if (!f.exists()) f.writeText("imprimir \"Hola desde LG\"\n")
                    abrir(f)
                }
            }
            .setNegativeButton("Cancelar", null)
            .show()
    }

    private fun elegir() {
        guardar()
        val lista = archivos()
        AlertDialog.Builder(this)
            .setTitle("Archivos")
            .setItems(lista.map { it.name }.toTypedArray()) { _, i -> abrir(lista[i]) }
            .setNeutralButton("Borrar actual") { _, _ -> borrar() }
            .setNegativeButton("Cerrar", null)
            .show()
    }

    private fun borrar() {
        val f = actual ?: return
        AlertDialog.Builder(this)
            .setTitle("¿Borrar ${f.name}?")
            .setPositiveButton("Borrar") { _, _ ->
                actual = null
                f.delete()
                abrir(primerArchivo())
            }
            .setNegativeButton("Cancelar", null)
            .show()
    }
}
