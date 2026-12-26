# Grand-V Android Probe

Projeto Android mínimo para coletar capacidades do WebView no aparelho-alvo antes de tentar integrar o runtime do Grand-V.

## Abrir e compilar
1. Abra a pasta `android-probe` no Android Studio.
2. Aguarde a sincronização do Gradle.
3. Conecte o Android por USB com depuração USB habilitada.
4. Execute a configuração `app` no aparelho.

Também é possível compilar com Gradle 8.9 e Android SDK 35:

```bash
gradle :app:assembleDebug
```

APK esperado: `app/build/outputs/apk/debug/app-debug.apk`.

## O que o teste verifica
- WebAssembly disponível no WebView.
- Presença de SharedArrayBuffer e crossOriginIsolated.
- Presença da API WebGPU e tentativa de obter um adaptador.
- Identificação do navegador, resolução e memória JS reportada.

## Limitações importantes
Este aplicativo é somente um diagnóstico, não contém o jogo Grand-V. A página local não recebe cabeçalhos HTTP COOP/COEP; portanto SharedArrayBuffer pode aparecer indisponível. A ausência de WebGPU no WebView também não prova que o Chrome do aparelho não tenha suporte. O resultado precisa ser comparado com o navegador Chrome atualizado.

O repositório upstream não fornece os dados proprietários do GTA V nem o runtime completo do jogo. Não inclua nem redistribua arquivos protegidos por direitos autorais. A integração do jogo depende de um runtime compatível e de arquivos obtidos legalmente pelo usuário.
