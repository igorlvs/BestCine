# BestCine Prisma para celular

A base é o [BestCine 1.1.40](https://github.com/BestCine/BestCine/tree/v1.1.40), com licença GPL v3. O arquivo `prisma-celular-1.1.40.1.patch` tem todas as mudanças desta edição.

```
git clone --branch v1.1.40 https://github.com/BestCine/BestCine.git
cd BestCine
git apply prisma-celular-1.1.40.1.patch
gradle :androidApp:assembleFullRelease -Pnuvio.android.distribution=full
```

São necessários o JDK 17 e o Android SDK. O endereço do servidor e as chaves vão em `local.properties`, que não faz parte do código. O APK sai sem assinatura quando não há chave configurada.
