# Contribuir a PJScript

## Estilo de codigo C
- Usar clang-format por defecto.
- Compilar con -Wall -Wextra.
- Usar snprintf en vez de strcpy/sprintf.

## Anadir funciones nativas
- Implementar en el modulo correspondiente.
- Registrar en el dispatch.
- Documentar en docs/AUDITORIA.md.

## Pull requests
- Incluir tests.
- Mantener compatibilidad hacia atras.
