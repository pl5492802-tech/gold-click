#ifndef GOLD_ATUALIZADOR_CONFIG_H
#define GOLD_ATUALIZADOR_CONFIG_H

/* Troque pelo caminho do SEU repositório GitHub antes de compilar.
   Exemplo: "pl5492802-tech/gold-clicker" */
#define GOLD_UPDATE_REPO "SEU_USUARIO/SEU_REPOSITORIO"
#define GOLD_UPDATE_MANIFEST_URL "https://github.com/" GOLD_UPDATE_REPO "/releases/latest/download/update.json"
#define GOLD_UPDATE_XEX_PATH "game:\\default.new.xex"
#define GOLD_GAME_XEX_PATH   "game:\\default.xex"
#define GOLD_OLD_XEX_PATH    "game:\\default.old.xex"
#define GOLD_PENDING_PATH    "game:\\update.pending"
#define GOLD_CERT_PATH       "game:\\cacert.pem"

#ifndef GOLD_CLICKER_VERSION
#define GOLD_CLICKER_VERSION "1.0.0"
#endif

#endif
