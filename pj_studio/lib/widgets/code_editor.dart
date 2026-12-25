import 'package:flutter/material.dart';

class CodeEditor extends StatelessWidget {
  final TextEditingController controller;
  const CodeEditor({super.key, required this.controller});

  @override
  Widget build(BuildContext context) {
    return TextField(
      controller: controller,
      maxLines: null,
      expands: true,
      style: const TextStyle(fontFamily: 'monospace', fontSize: 14),
      decoration: const InputDecoration(
        border: OutlineInputBorder(),
        hintText: 'Escribe codigo PJScript aqui...',
      ),
    );
  }
}
