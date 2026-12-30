// A atualização pelo GitHub desta edição: ordem das versões e escolha do anexo.
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "atualizacao_extraida.inc"
#define ANEXO(nome,digest) "{\"name\":\"" nome "\"," digest "\"browser_download_url\": \"https://github.com/x/" nome "\"},"
int main(void) {
  char url[512],hash[80],tag[48];
  assert(maisNova("1.1.39.1","1.1.38") && maisNova("1.1.39.1","1.1.39"));
  assert(maisNova("1.1.39.2","1.1.39.1") && maisNova("1.1.39.10","1.1.39.9"));
  assert(maisNova("1.1.40.1","1.1.39.7") && maisNova("1.2.0.1","1.1.99.9"));
  assert(!maisNova("1.1.39.1","1.1.39.1") && !maisNova("1.1.39.1","1.1.39.2") && !maisNova("1.1.39","1.1.39.1"));
  const char *json="{\"tag_name\": \"v1.1.39.2\",\"assets\":["
    ANEXO("BestCine-Prisma-1.1.39.2-tizen.tpk","\"digest\":\"sha256:aaaa\",")
    ANEXO("BestCine-Prisma-1.1.39.2-android-tv.apk","\"digest\":\"sha256:bbbb\",")
    ANEXO("BestCine-Prisma-1.1.39.2-windows.msi","\"digest\":\"sha256:cccc\",") "]}";
  assert(textoJson(json,"tag_name",tag,sizeof tag) && !strcmp(tag,"v1.1.39.2"));
  // Com outras plataformas na mesma release, a TV pega o APK dela e o hash dele.
  assert(acharAnexo(json,url,sizeof url,hash,sizeof hash,AT_APK_SUFIXO));
  assert(!strcmp(url,"https://github.com/x/BestCine-Prisma-1.1.39.2-android-tv.apk") && !strcmp(hash,"bbbb"));
  // Sem o APK, ou sem hash, não há atualização a oferecer.
  assert(!acharAnexo("[" ANEXO("a-android.apk","\"digest\":\"sha256:aaaa\",") "]",url,sizeof url,hash,sizeof hash,AT_APK_SUFIXO));
  assert(!acharAnexo("[" ANEXO("a-android-tv.apk","") "]",url,sizeof url,hash,sizeof hash,AT_APK_SUFIXO));
  assert(strstr(AT_URL,"/igorlvs/BestCine/releases/latest"));
  puts("OK: ordem das versoes, APK e hash certos entre varias plataformas, repositorio desta edicao.");
}
