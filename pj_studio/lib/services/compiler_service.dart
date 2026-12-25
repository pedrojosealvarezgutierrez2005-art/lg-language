import 'dart:io';
import 'package:path/path.dart' as p;

class CompilerService {
  static Future<String> run(String source) async {
    final dir = Directory.systemTemp.createTempSync('pj_');
    final file = File(p.join(dir.path, 'main.pj'));
    await file.writeAsString(source);
    final result = await Process.run('./pj', [file.path]);
    final out = StringBuffer();
    if (result.stdout.toString().trim().isNotEmpty) out.writeln(result.stdout);
    if (result.stderr.toString().trim().isNotEmpty) out.writeln(result.stderr);
    if (result.exitCode != 0) out.writeln('Exit code: ${result.exitCode}');
    return out.toString();
  }
}
