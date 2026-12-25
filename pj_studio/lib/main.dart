import 'package:flutter/material.dart';
import 'widgets/code_editor.dart';
import 'services/compiler_service.dart';

void main() {
  runApp(const PjStudioApp());
}

class PjStudioApp extends StatelessWidget {
  const PjStudioApp({super.key});

  @override
  Widget build(BuildContext context) {
    return MaterialApp(
      title: 'PJ Studio',
      theme: ThemeData(
        useMaterial3: true,
        colorScheme: ColorScheme.fromSeed(seedColor: Colors.indigo),
      ),
      home: const HomePage(),
    );
  }
}

class HomePage extends StatefulWidget {
  const HomePage({super.key});

  @override
  State<HomePage> createState() => _HomePageState();
}

class _HomePageState extends State<HomePage> {
  final TextEditingController _controller = TextEditingController();
  final List<String> _tabs = ['main.pj'];
  int _tabIndex = 0;
  String _terminal = '';
  bool _running = false;

  Future<void> _run() async {
    setState(() {
      _running = true;
      _terminal = 'Compilando...\n';
    });
    final result = await CompilerService.run(_controller.text);
    setState(() {
      _terminal = result;
      _running = false;
    });
  }

  @override
  Widget build(BuildContext context) {
    return Scaffold(
      appBar: AppBar(title: const Text('PJ Studio')),
      drawer: Drawer(
        child: ListView(
          children: const [
            DrawerHeader(child: Text('Archivos')),
            ListTile(title: Text('main.pj')),
          ],
        ),
      ),
      body: Column(
        children: [
          Expanded(
            child: CodeEditor(controller: _controller),
          ),
          SizedBox(
            height: 180,
            child: Container(
              color: Colors.black,
              padding: const EdgeInsets.all(8),
              child: SingleChildScrollView(
                child: Text(
                  _terminal,
                  style: const TextStyle(color: Colors.green, fontFamily: 'monospace'),
                ),
              ),
            ),
          ),
        ],
      ),
      floatingActionButton: FloatingActionButton(
        onPressed: _running ? null : _run,
        child: const Icon(Icons.play_arrow),
      ),
    );
  }
}
