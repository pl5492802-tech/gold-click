#include <math.h>
#include <stdio.h>
#include <string.h>
#include "game.h"

int g_idioma;

const Gerador GER[NGER] = {
    { "Peneira",          "Separa pó de ouro do rio",        15,     0.2, "Tamiz", "Separa polvo de oro del río" },
    { "Garimpeiro",       "Cava ouro dia e noite",           100,    1, "Minero", "Cava oro día y noche" },
    { "Carrinho de Mina", "Traz pedras cheias de ouro",      1100,   8, "Vagoneta", "Trae piedras llenas de oro" },
    { "Escavadeira",      "Revira a montanha inteira",       12000,  47, "Excavadora", "Remueve la montaña entera" },
    { "Mina Profunda",    "Veios de ouro lá no fundo",       130000, 260, "Mina Profunda", "Vetas de oro allá en el fondo" },
    { "Refinaria",        "Derrete minério em ouro puro",    1.8e6,  1400, "Refinería", "Funde mineral en oro puro" },
    { "Banco de Ouro",    "Ouro que gera mais ouro",         3.3e7,  7800, "Banco de Oro", "Oro que genera más oro" },
    { "Portal Dourado",   "Busca ouro em outro mundo",       6e8,    44000, "Portal Dorado", "Busca oro en otro mundo" },
    { "Satélite Dourado", "Procura ouro do espaço", 1.2e10, 260000, "Satélite Dorado", "Busca oro desde el espacio" },
    { "Planeta de Ouro", "Um mundo inteiro de ouro", 2.5e11, 1600000, "Planeta de Oro", "Un mundo entero de oro" },
};

const Gerador GERC[NGER] = {
    { "Martelinho",          "Lasca cristais da parede", 20, 0.3, "Martillito", "Saca astillas de cristal" },
    { "Lapidador",           "Corta cristais brutos", 140, 1.5, "Tallador", "Corta cristales en bruto" },
    { "Caverna de Quartzo",  "Paredes cobertas de quartzo", 1500, 11, "Cueva de Cuarzo", "Paredes cubiertas de cuarzo" },
    { "Broca de Gelo",       "Fura o gelo atrás de cristais", 16500, 65, "Taladro de Hielo", "Perfora el hielo buscando cristales" },
    { "Geodo Gigante",       "Uma pedra oca cheia de brilho", 180000, 360, "Geoda Gigante", "Una piedra hueca llena de brillo" },
    { "Forja Prismática",    "Funde luz em cristal", 2.5e6, 2000, "Forja Prismática", "Funde luz en cristal" },
    { "Jardim de Cristal",   "Cristais que crescem sozinhos", 4.6e7, 11000, "Jardín de Cristal", "Cristales que crecen solos" },
    { "Coração do Cristal",  "A fonte de todo cristal", 8.4e8, 63000, "Corazón del Cristal", "La fuente de todo cristal" },
    { "Palácio de Cristal", "Salões que brilham", 1.7e10, 370000, "Palacio de Cristal", "Salones que brillan" },
    { "Lua de Cristal", "Uma lua toda lapidada", 3.5e11, 2300000, "Luna de Cristal", "Una luna toda tallada" },
};

const Poder PODC[NPODC] = {
    { "Picareta de Quartzo", "Clique de cristal vale o dobro",        200,   "Pico de Cuarzo", "El clic de cristal vale el doble" },
    { "Lente de Aumento",    "Produção de cristal +50%",              5000,  "Lupa", "Producción de cristal +50%" },
    { "Martelo Rúnico",      "Clique de cristal vale o triplo",       50000, "Martillo Rúnico", "El clic de cristal vale el triple" },
    { "Eco de Cristal",      "Produção de cristal x2",                5e5,   "Eco de Cristal", "Producción de cristal x2" },
    { "Prisma Dourado",      "Cada barra de ouro dá +2% de cristal",  5e6,   "Prisma Dorado", "Cada lingote de oro da +2% de cristal" },
    { "Coração Pulsante",    "Produção de cristal x3",                5e7,   "Corazón Latiente", "Producción de cristal x3" },
};

const Gerador GERL[NGER] = {
    { "Balde de Pedra",       "Recolhe lava que escorre", 30, 0.4, "Cubo de Piedra", "Recoge la lava que gotea" },
    { "Coletor de Lava",      "Puxa lava das rachaduras", 210, 2, "Colector de Lava", "Saca lava de las grietas" },
    { "Rio de Fogo",          "Um rio inteiro de magma", 2300, 17, "Río de Fuego", "Un río entero de magma" },
    { "Fornalha",             "Derrete rocha sem parar", 25000, 95, "Horno", "Funde roca sin parar" },
    { "Gêiser",               "Jatos de magma do chão", 270000, 540, "Géiser", "Chorros de magma del suelo" },
    { "Dragão Adormecido",    "Ronca e cospe fogo", 3.8e6, 2900, "Dragón Dormido", "Ronca y escupe fuego" },
    { "Caldeirão Vulcânico",  "Ferve o coração da montanha", 7e7, 16500, "Caldero Volcánico", "Hierve el corazón de la montaña" },
    { "Coração do Vulcão",    "A fonte de todo magma", 1.25e9, 92000, "Corazón del Volcán", "La fuente de todo el magma" },
    { "Fênix de Fogo", "Renasce cheia de magma", 2.5e10, 540000, "Fénix de Fuego", "Renace llena de magma" },
    { "Núcleo do Planeta", "O fogo do centro", 5.2e11, 3300000, "Núcleo del Planeta", "El fuego del centro" },
};


const Gerador GERW[NGER] = {
    { "Coral Pequeno", "Um coral cresce lentamente", 10, 0.15, "Coral Pequeno", "Un coral crece lentamente" },
    { "Jardim de Algas", "Algas protegem novos corais", 70, 0.7, "Jardín de Algas", "Las algas protegen nuevos corales" },
    { "Recife Vivo", "Um recife produz corais", 770, 5.5, "Arrecife Vivo", "Un arrecife produce corales" },
    { "Fazenda de Corais", "Cultivo submarino de corais", 8400, 33, "Granja de Corales", "Cultivo submarino de corales" },
    { "Caverna Marinha", "Corais raros nas cavernas", 91000, 180, "Cueva Marina", "Corales raros en cuevas" },
    { "Santuário Abissal", "Um santuário cheio de vida", 1.25e6, 980, "Santuario Abisal", "Un santuario lleno de vida" },
    { "Cidade Submersa", "A cidade cultiva corais", 2.3e7, 5500, "Ciudad Sumergida", "La ciudad cultiva corales" },
    { "Coração do Oceano", "A fonte de todos os corais", 4.2e8, 31000, "Corazón del Océano", "La fuente de todos los corales" },
    { "Baleia Ancestral", "Carrega recifes nas costas", 8.4e9, 180000, "Ballena Ancestral", "Lleva arrecifes a cuestas" },
    { "Trono de Netuno", "O rei dos mares ajuda", 1.75e11, 1100000, "Trono de Neptuno", "Ayuda el rey del mar" },
};

const Poder PODW[NPODW] = {
    { "Luvas de Coral",     "Clique de coral vale o dobro",                   200,   "Guantes de Coral", "El clic de coral vale el doble" },
    { "Rede de Pesca",      "Clique ganha +5% da produção por segundo",       5000,  "Red de Pesca", "El clic gana +5% de la producción por segundo" },
    { "Recife Colorido",    "Diversidade sobe de +12% para +20% por tipo",    50000, "Arrecife Colorido", "Diversidad sube de +12% a +20% por tipo" },
    { "Cardume",            "Produção x2 com 5 tipos de máquina ou mais",     5e5,   "Cardumen", "Producción x2 con 5 tipos de máquina o más" },
    { "Jardim Abissal",     "Cada máquina de coral dá +2% de produção",       5e6,   "Jardín Abisal", "Cada máquina de coral da +2% de producción" },
    { "Coração do Oceano",  "Produção x3 (x5 com os 8 tipos de máquina)",     5e7,   "Corazón del Océano", "Producción x3 (x5 con los 8 tipos de máquina)" },
};

const Gerador GERA[NGER] = {
    { "Poeira Estelar", "Grãos de luz flutuando no vazio", 45, 0.6, "Polvo Estelar", "Granos de luz flotando en el vacío" },
    { "Cometa", "Um cometa deixa um rastro de estrelas", 300, 3, "Cometa", "Un cometa deja un rastro de estrellas" },
    { "Estrela Anã", "Uma pequena estrela que nunca apaga", 3300, 25, "Estrella Enana", "Una pequeña estrella que nunca se apaga" },
    { "Nebulosa", "Berçário de novas estrelas", 36000, 140, "Nebulosa", "Cuna de nuevas estrellas" },
    { "Constelação", "Desenhos de luz no céu", 390000, 780, "Constelación", "Dibujos de luz en el cielo" },
    { "Buraco Negro", "Dobra o espaço e a luz", 5.4e6, 4200, "Agujero Negro", "Dobla el espacio y la luz" },
    { "Galáxia", "Bilhões de estrelas girando", 1e8, 23000, "Galaxia", "Miles de millones de estrellas girando" },
    { "Coração do Cosmos", "A fonte de todas as estrelas", 1.8e9, 130000, "Corazón del Cosmos", "La fuente de todas las estrellas" },
    { "Quasar", "O farol do universo", 3.6e10, 770000, "Cuásar", "El faro del universo" },
    { "Multiverso", "Estrelas de outros universos", 7.5e11, 4700000, "Multiverso", "Estrellas de otros universos" },
};

const Poder PODA[NPODA] = {
    { "Luvas Estelares",    "Clique de estrela vale o dobro",                 200,   "Guantes Estelares", "El clic de estrella vale el doble" },
    { "Vento Solar",        "Cada máquina de coral dá +0,5% de estrelas",     5000,  "Viento Solar", "Cada máquina de coral da +0,5% de estrellas" },
    { "Supernova",          "Clique ganha +10% da produção por segundo",      50000, "Supernova", "El clic gana +10% de la producción por segundo" },
    { "Aurora Cósmica",     "A Órbita dobra: +1% por máquina dos outros mundos", 5e5, "Aurora Cósmica", "La Órbita se duplica: +1% por máquina de otros mundos" },
    { "Constelação Viva",   "Cada tipo com 25+ máquinas dá x1,25",            5e6,   "Constelación Viva", "Cada tipo con 25+ máquinas da x1,25" },
    { "Coração do Cosmos",  "Produção x3 e clique de estrela x2",             5e7,   "Corazón del Cosmos", "Producción x3 y clic de estrella x2" },
};

const Poder PODL[NPODL] = {
    { "Luvas de Amianto",   "Clique de lava vale o dobro",           200,   "Guantes Ignífugos", "El clic de lava vale el doble" },
    { "Fole de Ferreiro",   "Produção de lava +50%",                 5000,  "Fuelle de Herrero", "Producción de lava +50%" },
    { "Pavio Curto",        "A erupção enche 2x mais rápido",        50000, "Mecha Corta", "La erupción se llena 2x más rápido" },
    { "Fúria do Vulcão",    "Erupção vale 60 s (antes 30 s)",        5e5,   "Furia del Volcán", "Erupción vale 60 s (antes 30 s)" },
    { "Cristal Derretido",  "Cada máquina de cristal dá +1% de lava", 5e6,  "Cristal Fundido", "Cada máquina de cristal da +1% de lava" },
    { "Núcleo Ardente",     "Produção de lava x3",                   5e7,   "Núcleo Ardiente", "Producción de lava x3" },
};

const Poder PODX[5][NPODX] = {
    { { "Peneira de Ouro", "Produção x2", 2e10, "Tamiz de Oro", "Producción x2" }, { "Luvas de Ouro", "Clique vale o triplo", 2e11, "Guantes de Oro", "El clic vale el triple" }, { "Corrida do Ouro", "Produção x3", 1e12, "Fiebre del Oro", "Producción x3" } },
    { { "Cristal Polido", "Produção x2", 5e8, "Cristal Pulido", "Producción x2" }, { "Toque de Safira", "Clique vale o triplo", 5e9, "Toque de Zafiro", "El clic vale el triple" }, { "Aurora de Cristal", "Produção x3", 5e10, "Aurora de Cristal", "Producción x3" } },
    { { "Magma Puro", "Produção x2", 5e8, "Magma Puro", "Producción x2" }, { "Punho de Obsidiana", "Clique vale o triplo", 5e9, "Puño de Obsidiana", "El clic vale el triple" }, { "Supervulcão", "Produção x3", 5e10, "Supervolcán", "Producción x3" } },
    { { "Corrente Marinha", "Produção x2", 5e8, "Corriente Marina", "Producción x2" }, { "Toque de Pérola", "Clique vale o triplo", 5e9, "Toque de Perla", "El clic vale el triple" }, { "Maré Gigante", "Produção x3", 5e10, "Marea Gigante", "Producción x3" } },
    { { "Poeira Brilhante", "Produção x2", 5e8, "Polvo Brillante", "Producción x2" }, { "Mão Estelar", "Clique vale o triplo", 5e9, "Mano Estelar", "El clic vale el triple" }, { "Big Bang", "Produção x3", 5e10, "Big Bang", "Producción x3" } },
};

static double extra_prod(const Jogo *j, int m) { return (j->podx[m] & 1 ? 2.0 : 1.0) * (j->podx[m] & 4 ? 3.0 : 1.0); }
static double extra_dedo(const Jogo *j, int m) { return j->podx[m] & 2 ? 3.0 : 1.0; }

const Poder POD[NPOD] = {
    { "Picareta de Ferro",    "Clique vale o dobro",                 100, "Pico de Hierro", "El clic vale el doble" },
    { "Luvas Ágeis",          "Combo chega até x4 (antes x2)",       500, "Guantes Ágiles", "Combo llega hasta x4 (antes x2)" },
    { "Olho de Garimpeiro",   "Chance de crítico: 5% para 15%",      2000, "Ojo de Minero", "Crítico: de 5% a 15%" },
    { "Picareta de Aço",      "Clique vale o dobro",                 5000, "Pico de Acero", "El clic vale el doble" },
    { "Ímã de Pepitas",       "Pepitas aparecem 2x mais",            10000, "Imán de Pepitas", "Pepitas salen 2x más" },
    { "Turno Dobrado",        "Produção automática +25%",            50000, "Doble Turno", "Producción automática +25%" },
    { "Braço Mecânico",       "Segure A para clicar sozinho",        40000, "Brazo Mecánico", "Mantén A para clic automático" },
    { "Toque de Midas",       "Clique ganha +2% da produção",        250000, "Toque de Midas", "El clic gana +2% de la producción" },
    { "Picareta de Diamante", "Clique vale o triplo",                2e6, "Pico de Diamante", "El clic vale el triple" },
    { "Dinamite",             "Produção automática +50%",            2e7, "Dinamita", "Producción automática +50%" },
    { "Trevo Dourado",        "Crítico vale x15 (antes x7)",         1e8, "Trébol Dorado", "Crítico vale x15 (antes x7)" },
    { "Broca a Laser",        "Produção automática x2",              2e9, "Taladro Láser", "Producción automática x2" },
};

const Conquista CONQ[NCONQ] = {
    /* ---- ouro (as 15 originais, agora com pontos e recompensas) ---- */
    { "Primeiro Brilho",   "Clique 1 vez",                    "Primer Brillo",       "Haz clic 1 vez",                  1, RC_NADA, 0 },
    { "Dedo Quente",       "Clique 100 vezes",                "Dedo Caliente",       "Haz clic 100 veces",              1, RC_NADA, 0 },
    { "Dedo de Aço",       "Clique 1.000 vezes",              "Dedo de Acero",       "Haz clic 1.000 veces",            2, RC_CLIQUE, 2 },
    { "Bolso Cheio",       "Junte 1.000 de ouro",             "Bolsillo Lleno",      "Junta 1.000 de oro",              1, RC_NADA, 0 },
    { "Milionário",        "Junte 1 milhão de ouro",          "Millonario",          "Junta 1 millón de oro",           2, RC_NADA, 0 },
    { "Bilionário",        "Junte 1 bilhão de ouro",          "Multimillonario",     "Junta mil millones de oro",       3, RC_BARATO, 1 },
    { "Patrão",            "Tenha 10 garimpeiros",            "Patrón",              "Ten 10 mineros",                  1, RC_NADA, 0 },
    { "Império",           "Tenha 50 máquinas",               "Imperio",             "Ten 50 máquinas",                 2, RC_NADA, 0 },
    { "Magnata",           "Tenha 150 máquinas",              "Magnate",             "Ten 150 máquinas",                3, RC_PEPITA, 5 },
    { "Sortudo",           "Acerte 50 críticos",              "Afortunado",          "Logra 50 críticos",               2, RC_CRITICO, 1 },
    { "Caçador",           "Pegue 1 pepita",                  "Cazador",             "Atrapa 1 pepita",                 1, RC_NADA, 0 },
    { "Colecionador",      "Pegue 25 pepitas",                "Coleccionista",       "Atrapa 25 pepitas",               2, RC_PEPITA_T, 1 },
    { "Poderoso",          "Compre 6 poderes",                "Poderoso",            "Compra 6 poderes",                2, RC_NADA, 0 },
    { "Completo",          "Compre todos os poderes",         "Completo",            "Compra todos los poderes",        4, RC_CLIQUE, 5 },
    { "Lingote",           "Faça 1 prestígio",                "Lingote",             "Haz 1 prestigio",                 3, RC_PEPITA, 5 },
    /* ---- cliques e sorte ---- */
    { "Mão de Ferro",      "Clique 10.000 vezes",             "Mano de Hierro",      "Haz clic 10.000 veces",           2, RC_CLIQUE, 3 },
    { "Mão Lendária",      "Clique 100.000 vezes",            "Mano Legendaria",     "Haz clic 100.000 veces",          4, RC_CLIQUE, 8 },
    { "Olho de Águia",     "Acerte 500 críticos",             "Ojo de Águila",       "Logra 500 críticos",              3, RC_CRITICO, 2 },
    /* ---- ouro, prestígio e Cofre ---- */
    { "Trilionário",       "Junte 1 trilhão de ouro",         "Billonario",          "Junta 1 billón de oro",           3, RC_NADA, 0 },
    { "Quatrilionário",    "Junte 1 quatrilhão de ouro",      "Cuatrillonario",      "Junta 1 mil billones de oro",     5, RC_BARATO, 3 },
    { "Veterano",          "Faça 5 prestígios",               "Veterano",            "Haz 5 prestigios",                2, RC_NADA, 0 },
    { "Mestre do Ouro",    "Faça 25 prestígios",              "Maestro del Oro",     "Haz 25 prestigios",               4, RC_BARATO, 2 },
    { "Banqueiro",         "Compre 1 barra maciça",           "Banquero",            "Compra 1 lingote macizo",         3, RC_NADA, 0 },
    { "Cofre Real",        "Compre 5 barras maciças",         "Cofre Real",          "Compra 5 lingotes macizos",       4, RC_PEPITA, 10 },
    { "Cofre Completo",    "Compre todas as barras maciças",  "Cofre Completo",      "Compra todos los lingotes macizos", 8, RC_CLIQUE, 10 },
    { "Industrial",        "Tenha 300 máquinas de ouro",      "Industrial",          "Ten 300 máquinas de oro",         3, RC_BARATO, 2 },
    /* ---- Mundo de Cristal ---- */
    { "Cristalizado",      "Junte 1.000 de cristal",          "Cristalizado",        "Junta 1.000 de cristal",          2, RC_NADA, 0 },
    { "Rei dos Cristais",  "Junte 1 bilhão de cristal",       "Rey de los Cristales","Junta mil millones de cristal",   5, RC_CLIQUE, 5 },
    { "Cadeia Perfeita",   "Tenha os 8 tipos de máquina de cristal", "Cadena Perfecta", "Ten los 8 tipos de máquina de cristal", 3, RC_PEPITA_T, 2 },
    { "Fábrica de Cristal","Tenha 150 máquinas de cristal",   "Fábrica de Cristal",  "Ten 150 máquinas de cristal",     3, RC_NADA, 0 },
    { "Poder Prismático",  "Compre todos os poderes de cristal", "Poder Prismático", "Compra todos los poderes de cristal", 3, RC_CRITICO, 2 },
    /* ---- Mundo de Lava e erupções ---- */
    { "Primeira Faísca",   "Junte 1.000 de lava",             "Primera Chispa",      "Junta 1.000 de lava",             2, RC_NADA, 0 },
    { "Senhor do Vulcão",  "Junte 1 bilhão de lava",          "Señor del Volcán",    "Junta mil millones de lava",      5, RC_CALOR, 15 },
    { "Caldeirão",         "Tenha 150 máquinas de lava",      "Caldero",             "Ten 150 máquinas de lava",        3, RC_BARATO, 2 },
    { "Poder Ardente",     "Compre todos os poderes de lava", "Poder Ardiente",      "Compra todos los poderes de lava", 3, RC_FRENESI, 5 },
    { "Primeira Erupção",  "Faça o vulcão entrar em erupção", "Primera Erupción",    "Haz que el volcán entre en erupción", 2, RC_NADA, 0 },
    { "Vulcânico",         "Provoque 25 erupções",            "Volcánico",           "Provoca 25 erupciones",           3, RC_CALOR, 10 },
    { "Apocalipse",        "Provoque 100 erupções",           "Apocalipsis",         "Provoca 100 erupciones",          5, RC_PEPITA, 10 },
    /* ---- pepitas e frenesi ---- */
    { "Caçador Veterano",  "Pegue 100 pepitas",               "Cazador Veterano",    "Atrapa 100 pepitas",              3, RC_PEPITA, 10 },
    { "Pirotécnico",       "Ative o frenesi 25 vezes",        "Pirotécnico",         "Activa el frenesí 25 veces",      4, RC_FRENESI, 5 },
    /* ---- offline e ranking ---- */
    { "Bem-vindo de Volta","Ganhe ouro com o console desligado", "Bienvenido de Vuelta", "Gana oro con la consola apagada", 2, RC_NADA, 0 },
    { "Dorminhoco",        "Deixe o offline no nível máximo", "Dormilón",            "Deja el offline al nivel máximo", 4, RC_OFFLINE, 10 },
    { "Competidor",        "Abra o ranking mundial",          "Competidor",          "Abre el ranking mundial",         2, RC_NADA, 0 },
    /* ---- ascensão e tempo ---- */
    { "Estrela Nascente",  "Ganhe 1 estrela na Ascensão",     "Estrella Naciente",   "Gana 1 estrella en la Ascensión", 5, RC_NADA, 0 },
    { "Constelação",       "Junte 10 estrelas",               "Constelación",        "Junta 10 estrellas",              8, RC_BARATO, 5 },
    { "Coroa Eterna",      "Junte 25 estrelas",               "Corona Eterna",       "Junta 25 estrellas",             15, RC_CLIQUE, 20 },
    { "Maratonista",       "Jogue por 10 horas",              "Maratonista",         "Juega 10 horas",                  3, RC_PEPITA_T, 2 },
    { "Viciado em Ouro",   "Jogue por 100 horas",             "Adicto al Oro",       "Juega 100 horas",                 5, RC_OFFLINE, 5 },
};

/* pontos e recompensas das conquistas ganhas */
int jogo_conq_pts(const Jogo *j)
{
    int n = 0;
    for (int i = 0; i < NCONQ; i++) if (j->conq[i]) n += CONQ[i].pts;
    return n;
}

int jogo_conq_rec(const Jogo *j, int rec)
{
    int n = 0;
    for (int i = 0; i < NCONQ; i++) if (j->conq[i] && CONQ[i].rec == rec) n += CONQ[i].val;
    return n;
}

int jogo_conq_qtd(const Jogo *j)
{
    int n = 0;
    for (int i = 0; i < NCONQ; i++) n += j->conq[i] != 0;
    return n;
}

static double rec_v(const Jogo *j, int rec, int teto)
{
    int v = jogo_conq_rec(j, rec);
    return v > teto ? teto : v;
}

const char *jogo_titulo(const Jogo *j)
{
    static const int lim[7] = { 0, 5, 12, 20, 30, 40, NCONQ };
    static const char *const pt[7] = { "Aprendiz", "Garimpeiro", "Prospector", "Mestre Minerador", "Barão do Ouro", "Lenda Viva", "Imortal Dourado" };
    static const char *const es[7] = { "Aprendiz", "Minero", "Prospector", "Maestro Minero", "Barón del Oro", "Leyenda Viva", "Inmortal Dorado" };
    int n = jogo_conq_qtd(j), k = 0;
    for (int i = 0; i < 7; i++) if (n >= lim[i]) k = i;
    return g_idioma ? es[k] : pt[k];
}

static int bonus_ativo(const Jogo *j, int p) { return j->bonus_t > 0 && j->premio == p; }

/* conquistas de desconto: ate -25% no preco das maquinas (todos os mundos) */
static double barato(const Jogo *j) { return 1.0 - 0.01 * rec_v(j, RC_BARATO, 25); }

static double desconto(const Jogo *j) { return (bonus_ativo(j, PR_PROMO) ? 0.5 : 1.0) * barato(j); }

static float sorteio(Jogo *j)       /* 0..1 */
{
    uint32_t x = j->rng;
    x ^= x << 13; x ^= x >> 17; x ^= x << 5;
    j->rng = x;
    return (float)(x >> 8) / 16777216.0f;
}

static float espera_pepita(Jogo *j)
{
    float t = 45.0f + 60.0f * sorteio(j);
    t *= 1.0f - 0.01f * (float)rec_v(j, RC_PEPITA, 50);
    return j->pod[P_IMA] ? t * 0.5f : t;
}

void jogo_novo(Jogo *j, uint32_t semente)
{
    memset(j, 0, sizeof *j);
    j->rng = semente ? semente : 0x1234567u;
    j->efeitos = j->vibracao = j->musica = 1;
    j->pepita_t = 30.0f;
}

static double extra_clique(const Jogo *j, int m);
static double bonus_geral(const Jogo *j)
{
    int n = 0;
    n = jogo_conq_pts(j);
    return (1.0 + 0.01 * n) * (1.0 + 0.05 * j->barras) * (j->frenesi > 0 ? 7.0 : 1.0) * (double)(1u << j->macicas)
         * jogo_bonus_cristal(j) * jogo_bonus_estrelas(j);
}

/* cada maquina de cristal da +2% em todo o ouro */
double jogo_bonus_cristal(const Jogo *j)
{
    int n = 0;
    for (int i = 0; i < NGER; i++) n += j->gerc[i];
    return 1.0 + 0.02 * n;
}

/* cada gerador dobra ao chegar em 25, 50, 100 e 200 unidades */
static double marco(int n)
{
    return (n >= 200 ? 16 : n >= 100 ? 8 : n >= 50 ? 4 : n >= 25 ? 2 : 1);
}

/* identidade de cada mundo:
   OURO    constante: custo x1,15, dobra em 25/50/100/200 (o ritmo base do jogo)
   CRISTAL cadeia:    custo x1,14 e cada maquina da +0,5% a cada maquina do nivel de baixo
   LAVA    explosiva: custo x1,20, dobra mais cedo (10/25/50/100) e rende ate +50% com a barra de calor cheia
   AQUA    recife:    custo x1,16 (o mais barato), dobra em 25/50/100/200 e cada TIPO de maquina diferente rende +12%
   CELESTE orbita:    custo x1,26 (o mais caro), marcos enormes (x3 em 10, x9 em 25, x27 em 50) e +0,5% por maquina dos outros mundos */
static double marco_lava(int n)
{
    return (n >= 100 ? 16 : n >= 50 ? 8 : n >= 25 ? 4 : n >= 10 ? 2 : 1);
}

static double cresc(int mundo)
{
    return mundo == 4 ? 1.26 : mundo == 3 ? 1.16 : mundo == 2 ? 1.20 : mundo == 1 ? 1.14 : 1.15;
}

static double marco_astro(int n)
{
    return (n >= 50 ? 27 : n >= 25 ? 9 : n >= 10 ? 3 : 1);
}

static int tipos_com(const int *g, int minimo)
{
    int t = 0;
    for (int i = 0; i < NGER; i++) if (g[i] >= minimo) t++;
    return t;
}

/* Mundo Aquatico: cada tipo de maquina diferente que o jogador tem rende +12% (+20% com o Recife Colorido) */
double jogo_bonus_recife(const Jogo *j)
{
    return 1.0 + (j->podw[2] ? 0.20 : 0.12) * tipos_com(j->gerw, 1);
}

/* Mundo Celestial: +0,5% (+1% com a Aurora Cosmica) por maquina de ouro, cristal, lava e coral */
double jogo_bonus_orbita(const Jogo *j)
{
    int n = 0;
    for (int i = 0; i < NGER; i++) n += j->ger[i] + j->gerc[i] + j->gerl[i] + j->gerw[i];
    return 1.0 + (j->poda[3] ? 0.01 : 0.005) * n;
}

/* cada maquina de cristal rende +0,5% por maquina do nivel de baixo */
static double sinergia_cristal(const Jogo *j, int i)
{
    return i > 0 ? 1.0 + 0.005 * j->gerc[i - 1] : 1.0;
}

/* calor da lava (0..1) vira ate +50% de producao: quem clica rende mais */
double jogo_bonus_calor(const Jogo *j)
{
    return 1.0 + 0.5 * (j->calor < 0 ? 0 : j->calor > 1 ? 1 : j->calor);
}

double jogo_por_segundo(const Jogo *j)
{
    double p = 0;
    for (int i = 0; i < NGER; i++) p += GER[i].producao * j->ger[i] * marco(j->ger[i]);
    if (j->pod[P_TURNO]) p *= 1.25;
    if (j->pod[P_DINAMITE]) p *= 1.5;
    if (j->pod[P_LASER]) p *= 2;
    return p * extra_prod(j, 0) * bonus_geral(j);
}

double jogo_cristal_por_segundo(const Jogo *j)
{
    int q = 0;
    q = jogo_conq_pts(j);
    double p = 0;
    for (int i = 0; i < NGER; i++) p += GERC[i].producao * j->gerc[i] * marco(j->gerc[i]) * sinergia_cristal(j, i);
    if (j->podc[1]) p *= 1.5;
    if (j->podc[3]) p *= 2;
    if (j->podc[4]) p *= 1.0 + 0.02 * j->barras;
    if (j->podc[5]) p *= 3;
    return p * extra_prod(j, 1) * (1.0 + 0.01 * q) * (j->frenesi > 0 ? 7.0 : 1.0) * jogo_bonus_lava(j)
             * (bonus_ativo(j, PR_RESSONANCIA) ? 15.0 : 1.0) * jogo_bonus_estrelas(j);
}

/* cada maquina de lava da +2% em todo o cristal */
double jogo_bonus_lava(const Jogo *j)
{
    int n = 0;
    for (int i = 0; i < NGER; i++) n += j->gerl[i];
    return 1.0 + 0.02 * n;
}

int jogo_lava_aberto(const Jogo *j)
{
    return jogo_cristal_aberto(j) && jogo_cristal_run(j) >= LAVA_ABRE;
}

double jogo_lava_por_segundo(const Jogo *j)
{
    int q = 0, nc = 0;
    q = jogo_conq_pts(j);
    for (int i = 0; i < NGER; i++) nc += j->gerc[i];
    double p = 0;
    for (int i = 0; i < NGER; i++) p += GERL[i].producao * j->gerl[i] * marco_lava(j->gerl[i]);
    if (j->podl[1]) p *= 1.5;
    if (j->podl[4]) p *= 1.0 + 0.01 * nc;
    if (j->podl[5]) p *= 3;
    return p * extra_prod(j, 2) * (1.0 + 0.01 * q) * (j->frenesi > 0 ? 7.0 : 1.0) * jogo_bonus_calor(j) * jogo_bonus_estrelas(j);
}

double jogo_lava_por_clique(const Jogo *j)
{
    int q = 0;
    q = jogo_conq_pts(j);
    double v = (1.0 + extra_clique(j, 2)) * (1.0 + 0.01 * q) * (j->frenesi > 0 ? 7.0 : 1.0) * jogo_bonus_estrelas(j);
    if (j->podl[0]) v *= 2;
    v *= 1.0 + 0.5 * j->clq[6];
    v *= extra_dedo(j, 2);
    v += 0.02 * jogo_lava_por_segundo(j);
    return v * jogo_mult_combo(j) * (1.0 + 0.01 * rec_v(j, RC_CLIQUE, 200));
}


int jogo_aqua_aberto(const Jogo *j)
{
    return jogo_lava_aberto(j) && j->magma_total >= AQUA_ABRE;
}

double jogo_aqua_por_segundo(const Jogo *j)
{
    double p = 0;
    for (int i = 0; i < NGER; i++) p += GERW[i].producao * j->gerw[i] * marco(j->gerw[i]);
    int tipos = tipos_com(j->gerw, 1), total = 0;
    for (int i = 0; i < NGER; i++) total += j->gerw[i];
    p *= jogo_bonus_recife(j);
    if (j->podw[3] && tipos >= 5) p *= 2;
    if (j->podw[4]) p *= 1.0 + 0.02 * total;
    if (j->podw[5]) p *= tipos >= NGER_ANT ? 5 : 3;
    return p * extra_prod(j, 3) * (1.0 + 0.01 * jogo_conq_pts(j)) * (j->frenesi > 0 ? 7.0 : 1.0) * jogo_bonus_estrelas(j);
}

double jogo_aqua_por_clique(const Jogo *j)
{
    return extra_dedo(j, 3) * (1.0 + 0.01 * jogo_conq_pts(j)) * (j->podw[0] ? 2.0 : 1.0) *
           (j->frenesi > 0 ? 7.0 : 1.0) * jogo_bonus_estrelas(j) *
           jogo_mult_combo(j) + (j->podw[1] ? 0.07 : 0.02) * jogo_aqua_por_segundo(j);
}

double jogo_custo_gerw(const Jogo *j, int i)
{
    return ceil(GERW[i].custo * pow(cresc(3), j->gerw[i]) * barato(j));
}

int jogo_comprar_gerw(Jogo *j, int i)
{
    double c = jogo_custo_gerw(j, i);
    if (!jogo_aqua_aberto(j) || j->corais < c || j->gerw[i] >= 999) {
        j->eventos |= EV_NEGADO; return 0;
    }
    j->corais -= c; j->gerw[i]++; j->maq_compradas++;
    j->eventos |= EV_COMPRA; return 1;
}

int jogo_astro_aberto(const Jogo *j)
{
    return jogo_aqua_aberto(j) && j->corais_total >= ASTRO_ABRE;
}

double jogo_astro_por_segundo(const Jogo *j)
{
    double p = 0;
    for (int i = 0; i < NGER; i++) p += GERA[i].producao * j->gera[i] * marco_astro(j->gera[i]);
    if (j->poda[1]) { int c = 0; for (int i = 0; i < NGER; i++) c += j->gerw[i]; p *= 1.0 + 0.005 * c; }
    if (j->poda[4]) p *= pow(1.25, tipos_com(j->gera, 25));
    if (j->poda[5]) p *= 3;
    p *= jogo_bonus_orbita(j);
    return p * extra_prod(j, 4) * (1.0 + 0.01 * jogo_conq_pts(j)) * (j->frenesi > 0 ? 7.0 : 1.0) * jogo_bonus_estrelas(j);
}

double jogo_astro_por_clique(const Jogo *j)
{
    return extra_dedo(j, 4) * (1.0 + 0.01 * jogo_conq_pts(j)) * (j->poda[0] ? 2.0 : 1.0) * (j->poda[5] ? 2.0 : 1.0) *
           (j->frenesi > 0 ? 7.0 : 1.0) * jogo_bonus_estrelas(j) *
           jogo_mult_combo(j) + (j->poda[2] ? 0.12 : 0.02) * jogo_astro_por_segundo(j);
}

double jogo_custo_gera(const Jogo *j, int i)
{
    return ceil(GERA[i].custo * pow(cresc(4), j->gera[i]) * barato(j));
}

int jogo_comprar_gera(Jogo *j, int i)
{
    double c = jogo_custo_gera(j, i);
    if (!jogo_astro_aberto(j) || j->astros < c || j->gera[i] >= 999) {
        j->eventos |= EV_NEGADO; return 0;
    }
    j->astros -= c; j->gera[i]++; j->maq_compradas++;
    j->eventos |= EV_COMPRA; return 1;
}

int jogo_comprar_poda(Jogo *j, int i)
{
    if (i < 0 || i >= NPODA || j->poda[i] || !jogo_astro_aberto(j) || j->astros < PODA[i].custo) {
        j->eventos |= EV_NEGADO; return 0;
    }
    j->astros -= PODA[i].custo; j->poda[i] = 1;
    j->eventos |= EV_COMPRA; return 1;
}

int jogo_cristal_aberto(const Jogo *j)
{
    return jogo_cofre_aberto(j);
}

float jogo_mult_combo(const Jogo *j)
{
    return 1.0f + j->combo * (j->pod[P_LUVA] ? 3.0f : 1.0f);
}

double jogo_cristal_por_clique(const Jogo *j)
{
    int q = 0;
    q = jogo_conq_pts(j);
    double v = (1.0 + extra_clique(j, 1)) * (1.0 + 0.01 * q) * (j->frenesi > 0 ? 7.0 : 1.0) * jogo_bonus_estrelas(j);
    if (j->podc[0]) v *= 2;
    if (j->podc[2]) v *= 3;
    v *= 1.0 + 0.5 * j->clq[3];
    v *= extra_dedo(j, 1);
    v += 0.02 * jogo_cristal_por_segundo(j);
    return v * jogo_mult_combo(j) * (1.0 + 0.01 * rec_v(j, RC_CLIQUE, 200));
}

double jogo_por_clique(const Jogo *j)
{
    double v = 1 + extra_clique(j, 0);
    if (j->pod[P_FERRO]) v *= 2;
    if (j->pod[P_ACO]) v *= 2;
    if (j->pod[P_DIAMANTE]) v *= 3;
    v *= extra_dedo(j, 0) * bonus_geral(j) * (1.0 + 0.5 * j->clq[0]);
    if (j->pod[P_MIDAS]) v += 0.02 * jogo_por_segundo(j);
    v += 0.005 * j->extra[0] * jogo_por_segundo(j);
    return v * jogo_mult_combo(j) * (1.0 + 0.01 * rec_v(j, RC_CLIQUE, 200));
}

static void ganhar(Jogo *j, double v)
{
    j->ouro += v;
    j->total_run += v;
    j->total_geral += v;
}

static void missoes_conferir(Jogo *j);

static void conferir(Jogo *j)
{
    int maquinas = 0, poderes = 0, mc = 0, ml = 0, pc = 0, pl = 0, tipos_c = 1;
    for (int i = 0; i < NGER; i++) {
        maquinas += j->ger[i]; mc += j->gerc[i]; ml += j->gerl[i];
        if (i < NGER_ANT && !j->gerc[i]) tipos_c = 0;
    }
    for (int i = 0; i < NPOD; i++) poderes += j->pod[i];
    for (int i = 0; i < NPODC; i++) pc += j->podc[i];
    for (int i = 0; i < NPODL; i++) pl += j->podl[i];
    const int afk_max = j->afk_tempo >= NAFK - 1 && j->afk_efic >= NAFK - 1;
    const int ok[NCONQ] = {
        /* ouro (originais) */
        j->cliques >= 1, j->cliques >= 100, j->cliques >= 1000,
        j->total_geral >= 1e3, j->total_geral >= 1e6, j->total_geral >= 1e9,
        j->ger[1] >= 10, maquinas >= 50, maquinas >= 150,
        j->criticos >= 50, j->pepitas >= 1, j->pepitas >= 25,
        poderes >= 6, poderes >= NPOD, j->prestigios >= 1,
        /* cliques e sorte */
        j->cliques >= 1e4, j->cliques >= 1e5, j->criticos >= 500,
        /* ouro, prestigio e Cofre */
        j->total_geral >= 1e12, j->total_geral >= 1e15, j->prestigios >= 5, j->prestigios >= 25,
        j->macicas >= 1, j->macicas >= 5, j->macicas >= NMACICA, maquinas >= 300,
        /* cristal */
        j->cristal_total >= 1e3, j->cristal_total >= 1e9, tipos_c, mc >= 150, pc >= NPODC,
        /* lava e erupcoes */
        j->magma_total >= 1e3, j->magma_total >= 1e9, ml >= 150, pl >= NPODL,
        j->erupcoes >= 1, j->erupcoes >= 25, j->erupcoes >= 100,
        /* pepitas e frenesi */
        j->pepitas >= 100, j->frenesis >= 25,
        /* offline e ranking */
        j->offline_vezes >= 1, afk_max, j->rank_vezes >= 1,
        /* ascensao e tempo */
        j->estrelas >= 1, j->estrelas >= 10, j->estrelas >= ESTRELAS_FINAL, j->segundos >= 36000.0, j->segundos >= 360000.0,
    };
    for (int i = 0; i < NCONQ; i++)
        if (ok[i] && !j->conq[i]) {
            j->conq[i] = 1;
            j->ultima_conquista = i;
            j->eventos |= EV_CONQUISTA;
        }
}

void jogo_clicar(Jogo *j)
{
    double v = j->mundo == 4 ? jogo_astro_por_clique(j) : j->mundo == 3 ? jogo_aqua_por_clique(j) : j->mundo == 2 ? jogo_lava_por_clique(j) : j->mundo ? jogo_cristal_por_clique(j) : jogo_por_clique(j);
    if (j->mundo == 2 && bonus_ativo(j, PR_FURIA)) v *= 25;
    if ((j->mundo == 1 && bonus_ativo(j, PR_CRITICO)) || sorteio(j) < (j->pod[P_PEPITA] ? 0.15f : 0.05f) + 0.01f * (j->mundo < 3 ? j->clq[j->mundo * 3 + 1] : 0) + 0.01f * (float)rec_v(j, RC_CRITICO, 20)) {
        v *= (j->pod[P_SORTE] ? 15 : 7) + (j->mundo < 3 ? j->clq[j->mundo * 3 + 2] : 0);
        j->criticos++;
        j->eventos |= EV_CRITICO;
    }
    if (j->mundo == 0 && sorteio(j) < 0.03f * j->extra[1]) v *= 2;   /* Clique Duplo */
    if (j->mundo == 1 && sorteio(j) < 0.03f * j->extra[2]) v *= 3;   /* Eco de Cristal */
    if (j->mundo == 1) v *= 1.0 + 0.10 * j->extra[3] * j->combo;     /* Combo Prismatico */
    if (j->mundo == 4) { j->astros += v; j->astros_total += v; }
    else if (j->mundo == 3) { j->corais += v; j->corais_total += v; }
    else if (j->mundo == 2) {
        j->magma += v; j->magma_total += v;
        j->calor += (j->podl[2] ? 0.04f : 0.02f) * (bonus_ativo(j, PR_CALOR) ? 6 : 1) * (1.0f + 0.2f * j->extra[4]) * (1.0f + 0.01f * (float)rec_v(j, RC_CALOR, 100));
        if (j->calor >= 1) {          /* ERUPCAO: varios segundos de lava de uma vez */
            j->erupcoes++;
            double e = (j->podl[3] ? 60 : 30) * jogo_lava_por_segundo(j) + 50 * v + 100;
            e *= 1.0 + 0.2 * j->extra[5];
            j->calor = 0;
            j->magma += e; j->magma_total += e;
            j->ultima_erupcao = e;
            j->eventos |= EV_ERUPCAO | EV_PEPITA;
        }
    } else if (j->mundo) { j->cristal += v; j->cristal_total += v; }
    else ganhar(j, v);
    j->ultimo_ganho = v;
    j->cliques++;
    j->combo += 0.045f;
    if (j->combo > 1) j->combo = 1;
    j->eventos |= EV_CLIQUE;
}

void jogo_passo(Jogo *j, float dt)
{
    ganhar(j, jogo_por_segundo(j) * dt);
    {   /* os dois mundos produzem o tempo todo */
        double c = jogo_cristal_por_segundo(j) * dt;
        j->cristal += c;
        j->cristal_total += c;
    }
    { double l = jogo_lava_por_segundo(j) * dt; j->magma += l; j->magma_total += l; }
    { double w = jogo_aqua_por_segundo(j) * dt; j->corais += w; j->corais_total += w; }
    { double e = jogo_astro_por_segundo(j) * dt; j->astros += e; j->astros_total += e; }
    j->calor -= dt * 0.03f;
    if (j->calor < 0) j->calor = 0;
    if (j->mundo == 1 && !jogo_cristal_aberto(j)) j->mundo = 0;
    if (j->mundo == 2 && !jogo_lava_aberto(j)) j->mundo = 0;
    if (j->mundo == 3 && !jogo_aqua_aberto(j)) j->mundo = 0;
    if (j->mundo == 4 && !jogo_astro_aberto(j)) j->mundo = 0;
    j->segundos += dt;
    j->combo -= dt * 0.22f;
    if (j->combo < 0) j->combo = 0;
    if (j->frenesi > 0) j->frenesi -= dt;
    if (j->bonus_t > 0) j->bonus_t -= dt;
    if (j->pepita_viva > 0) {
        j->pepita_viva -= dt;
        if (j->pepita_viva <= 0) j->pepita_t = espera_pepita(j);
    } else if ((j->pepita_t -= dt) <= 0) {
        j->pepita_viva = 9.0f + (float)rec_v(j, RC_PEPITA_T, 10);
        j->pepita_x = 80 + (int)(sorteio(j) * 380);
        j->pepita_y = 220 + (int)(sorteio(j) * 280);
        j->eventos |= EV_PEPITA_SURGIU;
    }
    conferir(j);
    missoes_conferir(j);
}

int jogo_clq_max(int k) { return k >= 7 ? 10 : k >= 3 ? 100 : k == 0 ? 20 : 10; }

int jogo_clq_nivel(const Jogo *j, int k)
{
    int m = j->mundo > 2 ? 2 : j->mundo; return k < 3 ? j->clq[m * 3 + k] : k == 3 ? j->dourado[m] : k < 7 ? j->tiers[m * 3 + k - 4] : j->extra[m * 2 + k - 7];
}

int jogo_clq_travado(const Jogo *j, int k) { return k > 3 && k < 7 && jogo_clq_nivel(j, k - 1) < 10 && !jogo_clq_nivel(j, k); }

/* quanto os cliques especiais somam na base do clique do mundo m */
static double extra_clique(const Jogo *j, int m)
{
    return j->dourado[m] + 10.0 * j->tiers[m * 3] + 100.0 * j->tiers[m * 3 + 1] + 1000.0 * j->tiers[m * 3 + 2];
}

double jogo_clq_custo(const Jogo *j, int k)
{
    static const double base[3] = { 200, 1000, 5000 }, mult[3] = { 1, 50, 200 };
    int n = jogo_clq_nivel(j, k);
    return n >= jogo_clq_max(k) ? 0 : ceil(k >= 7 ? (k == 7 ? 5e4 : 2e5) * mult[j->mundo > 2 ? 2 : j->mundo] * pow(2.5, n) : k >= 3 ? (k == 3 ? 100 : k == 4 ? 5000 : k == 5 ? 2e5 : 8e6) * mult[j->mundo > 2 ? 2 : j->mundo] * pow(1.15, n) : base[k] * mult[j->mundo > 2 ? 2 : j->mundo] * pow(k ? 4.0 : 3.0, n));
}

int jogo_comprar_clq(Jogo *j, int k)
{
    double c = jogo_clq_custo(j, k);
    double *saldo = j->mundo == 4 ? &j->astros : j->mundo == 3 ? &j->corais : j->mundo == 2 ? &j->magma : j->mundo ? &j->cristal : &j->ouro;
    if (c <= 0 || *saldo < c || jogo_clq_travado(j, k)) { j->eventos |= EV_NEGADO; return 0; }
    *saldo -= c;
    { int m = j->mundo > 2 ? 2 : j->mundo;
      if (k == 3) j->dourado[m]++;
      else if (k < 3) j->clq[m * 3 + k]++;
      else if (k < 7) j->tiers[m * 3 + k - 4]++;
      else j->extra[m * 2 + k - 7]++;
    }
    j->eventos |= EV_COMPRA;
    return 1;
}

int jogo_pegar_pepita(Jogo *j)
{
    if (j->pepita_viva <= 0) return 0;
    j->pepita_viva = 0;
    j->pepita_t = espera_pepita(j);
    j->pepitas++;
    /* cada mundo tem seus premios */
    static const uint8_t tab[5][4] = {
        { PR_OURO, PR_FRENESI,     PR_PROMO,   PR_TESOURO },
        { PR_OURO, PR_RESSONANCIA, PR_CRITICO, PR_TESOURO },
        { PR_OURO, PR_FURIA,       PR_CALOR,   PR_ERUPCAO },
        { PR_OURO, PR_FRENESI,     PR_PROMO,   PR_TESOURO },
        { PR_OURO, PR_FRENESI,     PR_PROMO,   PR_TESOURO },
    };
    float r = sorteio(j);
    int m = j->mundo;
    j->premio = tab[m][r < 0.35f ? 0 : r < 0.65f ? 1 : r < 0.90f ? 2 : 3];
    j->ultima_pepita = 0;
    j->bonus_t = 0;
    double v = m == 4 ? 120 * jogo_astro_por_segundo(j) + 30 * jogo_astro_por_clique(j) + 50
             : m == 3 ? 120 * jogo_aqua_por_segundo(j) + 30 * jogo_aqua_por_clique(j) + 50
             : m == 2 ? 120 * jogo_lava_por_segundo(j) + 30 * jogo_lava_por_clique(j) + 50
             : m == 1 ? 120 * jogo_cristal_por_segundo(j) + 30 * jogo_cristal_por_clique(j) + 50
             : 120 * jogo_por_segundo(j) + 30 * jogo_por_clique(j) + 50;
    if (j->premio == PR_FRENESI) { j->frenesi = 20.0f + (float)rec_v(j, RC_FRENESI, 30); j->frenesis++; }
    else if (j->premio == PR_OURO || j->premio == PR_TESOURO || j->premio == PR_ERUPCAO) {
        if (j->premio == PR_TESOURO) v *= 10;
        if (j->premio == PR_ERUPCAO) {
            v = 300 * jogo_lava_por_segundo(j) + 200 * jogo_lava_por_clique(j) + 500;
            j->eventos |= EV_ERUPCAO;
            j->erupcoes++;
            j->ultima_erupcao = v;
        }
        if (m == 4)      { j->astros += v; j->astros_total += v; }
        else if (m == 3) { j->corais += v; j->corais_total += v; }
        else if (m == 2) { j->magma += v; j->magma_total += v; }
        else if (m == 1) { j->cristal += v; j->cristal_total += v; }
        else ganhar(j, v);
        j->ultima_pepita = v;
    } else j->bonus_t = j->premio == PR_PROMO || j->premio == PR_RESSONANCIA ? 20.0f : 15.0f;
    j->eventos |= EV_PEPITA;
    return 1;
}

double jogo_custo_gerador(const Jogo *j, int i)
{
    return ceil(GER[i].custo * pow(1.15, j->ger[i]) * desconto(j));
}

int jogo_comprar_gerador(Jogo *j, int i)
{
    double c = jogo_custo_gerador(j, i);
    if (j->ouro < c || j->ger[i] >= 999) { j->eventos |= EV_NEGADO; return 0; }
    j->ouro -= c;
    j->ger[i]++;
    j->maq_compradas++;
    j->eventos |= EV_COMPRA;
    return 1;
}

double jogo_custo_gerc(const Jogo *j, int i)
{
    return ceil(GERC[i].custo * pow(cresc(1), j->gerc[i]) * barato(j));
}

int jogo_comprar_gerc(Jogo *j, int i)
{
    double c = jogo_custo_gerc(j, i);
    if (!jogo_cristal_aberto(j) || j->cristal < c || j->gerc[i] >= 999) { j->eventos |= EV_NEGADO; return 0; }
    j->cristal -= c;
    j->gerc[i]++;
    j->maq_compradas++;
    j->eventos |= EV_COMPRA;
    return 1;
}

int jogo_comprar_podc(Jogo *j, int i)
{
    if (j->podc[i] || !jogo_cristal_aberto(j) || j->cristal < PODC[i].custo) { j->eventos |= EV_NEGADO; return 0; }
    j->cristal -= PODC[i].custo;
    j->podc[i] = 1;
    j->eventos |= EV_COMPRA;
    return 1;
}

double jogo_custo_gerl(const Jogo *j, int i)
{
    return ceil(GERL[i].custo * pow(cresc(2), j->gerl[i]) * barato(j));
}

int jogo_comprar_gerl(Jogo *j, int i)
{
    double c = jogo_custo_gerl(j, i);
    if (!jogo_lava_aberto(j) || j->magma < c || j->gerl[i] >= 999) { j->eventos |= EV_NEGADO; return 0; }
    j->magma -= c;
    j->gerl[i]++;
    j->maq_compradas++;
    j->eventos |= EV_COMPRA;
    return 1;
}

int jogo_comprar_podl(Jogo *j, int i)
{
    if (j->podl[i] || !jogo_lava_aberto(j) || j->magma < PODL[i].custo) { j->eventos |= EV_NEGADO; return 0; }
    j->magma -= PODL[i].custo;
    j->podl[i] = 1;
    j->eventos |= EV_COMPRA;
    return 1;
}

int jogo_comprar_podw(Jogo *j, int i)
{
    if (i < 0 || i >= NPODW || j->podw[i] || !jogo_aqua_aberto(j) || j->corais < PODW[i].custo) {
        j->eventos |= EV_NEGADO; return 0;
    }
    j->corais -= PODW[i].custo; j->podw[i] = 1;
    j->eventos |= EV_COMPRA; return 1;
}

/* ouro -> cristal -> lava -> ouro, pulando os trancados */
int jogo_mundo_aberto(const Jogo *j, int m)
{
    if (m == 0) return 1;
    if (m == 1) return jogo_cristal_aberto(j);
    if (m == 2) return jogo_lava_aberto(j);
    if (m == 3) return jogo_aqua_aberto(j);
    if (m == 4) return jogo_astro_aberto(j);
    return 0;
}

int jogo_ir_mundo(Jogo *j, int m)
{
    if (!jogo_mundo_aberto(j, m)) { j->eventos |= EV_NEGADO; return 0; }
    if (m != j->mundo) { j->mundo = (uint8_t)m; j->combo = 0; }
    return 1;
}

int jogo_trocar_mundo(Jogo *j)
{
    int m = (j->mundo + 1) % 5;
    if (m == 1 && !jogo_cristal_aberto(j)) m = 0;
    if (m == 2 && !jogo_lava_aberto(j)) m = 0;
    if (m == 3 && !jogo_aqua_aberto(j)) m = 0;
    if (m == 4 && !jogo_astro_aberto(j)) m = 0;
    if (m == j->mundo) { j->eventos |= EV_NEGADO; return 0; }
    j->mundo = (uint8_t)m;
    j->combo = 0;
    return 1;
}

int jogo_comprar_podx(Jogo *j, int i)
{
    int m = j->mundo;
    double *saldo = m == 4 ? &j->astros : m == 3 ? &j->corais : m == 2 ? &j->magma : m ? &j->cristal : &j->ouro;
    if (i < 0 || i >= NPODX || !jogo_mundo_aberto(j, m) || (j->podx[m] >> i & 1) || *saldo < PODX[m][i].custo) {
        j->eventos |= EV_NEGADO; return 0;
    }
    *saldo -= PODX[m][i].custo;
    j->podx[m] |= (uint8_t)(1 << i);
    j->eventos |= EV_COMPRA;
    return 1;
}

int jogo_comprar_poder(Jogo *j, int i)
{
    if (j->pod[i] || j->ouro < POD[i].custo) { j->eventos |= EV_NEGADO; return 0; }
    j->ouro -= POD[i].custo;
    j->pod[i] = 1;
    j->eventos |= EV_COMPRA;
    return 1;
}

/* ---------- ascensao ---------- */
double jogo_cristal_run(const Jogo *j) { double r = j->cristal_total - j->cristal_base; return r > 0 ? r : 0; }
double jogo_magma_run(const Jogo *j)   { double r = j->magma_total - j->magma_base; return r > 0 ? r : 0; }

double jogo_bonus_estrelas(const Jogo *j) { return 1.0 + 0.5 * (double)j->estrelas; }

uint32_t jogo_estrelas_ganhas(const Jogo *j)
{
    double r = jogo_magma_run(j);
    if (r < ASC_MIN) return 0;
    double n = floor(sqrt(r / ASC_MIN));
    return n > 1e6 ? 1000000u : (uint32_t)n;
}

/* reinicia os tres mundos. Fica: conquistas, Cofre (barras, macicas, prestigios), melhorias offline, estatisticas e ranking */
int jogo_ascender(Jogo *j)
{
    uint32_t n = jogo_estrelas_ganhas(j);
    if (!n) { j->eventos |= EV_NEGADO; return 0; }
    j->estrelas += n;
    j->ascensoes++;
    j->cristal_base = j->cristal_total;
    j->magma_base = j->magma_total;
    j->ouro = j->total_run = 0;
    j->cristal = j->magma = j->corais = j->astros = 0;
    memset(j->gera, 0, sizeof j->gera); memset(j->poda, 0, sizeof j->poda);
    memset(j->ger, 0, sizeof j->ger);
    memset(j->gerc, 0, sizeof j->gerc);
    memset(j->gerl, 0, sizeof j->gerl);
    memset(j->gerw, 0, sizeof j->gerw); memset(j->podw, 0, sizeof j->podw); memset(j->podw, 0, sizeof j->podw); memset(j->podw, 0, sizeof j->podw);
    memset(j->pod, 0, sizeof j->pod);
    memset(j->podx, 0, sizeof j->podx);
    memset(j->podc, 0, sizeof j->podc);
    memset(j->podl, 0, sizeof j->podl);
    memset(j->clq, 0, sizeof j->clq);
    memset(j->dourado, 0, sizeof j->dourado);
    memset(j->tiers, 0, sizeof j->tiers);
    memset(j->extra, 0, sizeof j->extra);
    j->mundo = 0;
    j->combo = j->frenesi = j->pepita_viva = j->bonus_t = j->calor = 0;
    j->pepita_t = 30.0f;
    j->ultima_erupcao = 0;
    j->eventos |= EV_PRESTIGIO;
    return 1;
}

uint32_t jogo_barras_ganhas(const Jogo *j)
{
    double n = floor(sqrt(j->total_run / 1e8));
    return n > 1e6 ? 1000000u : (uint32_t)n;
}

int jogo_prestigiar(Jogo *j)
{
    uint32_t n = jogo_barras_ganhas(j);
    if (!n) { j->eventos |= EV_NEGADO; return 0; }
    j->barras += n;
    j->clq[0] = j->clq[1] = j->clq[2] = j->dourado[0] = j->tiers[0] = j->tiers[1] = j->tiers[2] = j->extra[0] = j->extra[1] = 0;
    j->prestigios++;
    j->ouro = j->total_run = 0;
    memset(j->ger, 0, sizeof j->ger);
    memset(j->pod, 0, sizeof j->pod);
    j->podx[0] = 0;
    j->combo = j->frenesi = j->pepita_viva = j->bonus_t = 0;
    j->pepita_t = 30.0f;
    j->eventos |= EV_PRESTIGIO;
    return 1;
}

int jogo_cofre_aberto(const Jogo *j)
{
    return j->macicas > 0 || j->prestigios >= PRESTIGIOS_COFRE || j->ascensoes > 0;
}

double jogo_custo_macica(const Jogo *j)
{
    double c = 1e9;
    for (int i = 0; i < j->macicas; i++) c *= 10;
    return c;
}

int jogo_comprar_macica(Jogo *j)
{
    double c = jogo_custo_macica(j);
    if (!jogo_cofre_aberto(j) || j->macicas >= NMACICA || j->ouro < c) { j->eventos |= EV_NEGADO; return 0; }
    j->ouro -= c;
    j->macicas++;
    j->eventos |= EV_PRESTIGIO;
    return 1;
}

/* ---------- compra em quantidade ---------- */
int jogo_lote(const Jogo *j, int mundo, int i, int n, double *custo)
{
    const Gerador *g = mundo == 4 ? GERA : mundo == 3 ? GERW : mundo == 2 ? GERL : mundo == 1 ? GERC : GER;
    double saldo = mundo == 4 ? j->astros : mundo == 3 ? j->corais : mundo == 2 ? j->magma : mundo == 1 ? j->cristal : j->ouro;
    int pos = mundo == 4 ? j->gera[i] : mundo == 3 ? j->gerw[i] : mundo == 2 ? j->gerl[i] : mundo == 1 ? j->gerc[i] : j->ger[i];
    int ate = n > 0 ? n : 999;
    double total = 0;
    int q = 0;
    *custo = 0;
    if ((mundo == 1 && !jogo_cristal_aberto(j)) || (mundo == 2 && !jogo_lava_aberto(j)) || (mundo == 3 && !jogo_aqua_aberto(j)) || (mundo == 4 && !jogo_astro_aberto(j))) return 0;
    if (pos + ate > 999) ate = 999 - pos;
    while (q < ate) {
        double c = ceil(g[i].custo * pow(cresc(mundo), pos + q) * (mundo ? barato(j) : desconto(j)));
        if (total + c > saldo) break;
        total += c;
        q++;
    }
    *custo = total;
    return q;
}

int jogo_comprar_lote(Jogo *j, int mundo, int i, int n)
{
    double c;
    int q = jogo_lote(j, mundo, i, n, &c), feitas = 0;
    if (!q) { j->eventos |= EV_NEGADO; return 0; }
    for (int k = 0; k < q; k++) {
        int ok = mundo == 4 ? jogo_comprar_gera(j, i) : mundo == 3 ? jogo_comprar_gerw(j, i) : mundo == 2 ? jogo_comprar_gerl(j, i) : mundo == 1 ? jogo_comprar_gerc(j, i) : jogo_comprar_gerador(j, i);
        if (!ok) break;
        feitas++;
    }
    j->eventos &= ~(unsigned)EV_NEGADO;
    return feitas;
}

/* ---------- ganho offline ----------
   Ao abrir o jogo, paga a producao das maquinas pelo tempo que o console ficou desligado,
   limitado por horas e por uma porcentagem (as duas melhoram com ouro, para sempre).
   Nao rende cliques, combo, frenesi nem pepitas.
   Contra a troca de data: o jogo guarda a maior hora ja vista e nunca a diminui. Voltar o
   relogio nao paga nada, e adiantar paga no maximo o limite uma vez: depois a data real
   precisa alcancar a hora guardada para voltar a render. */
static const int AFK_HORAS[NAFK] = { 2, 4, 8, 12, 24 };
static const int AFK_PCT[NAFK] = { 20, 30, 40, 50, 60 };
static const double AFK_CUSTO[2][NAFK - 1] = { { 2e6, 5e7, 1e9, 2e10 }, { 1e6, 2e7, 4e8, 8e9 } };
#define HORA_MIN 1100000000LL      /* antes disso (nov/2004) o relogio do console se perdeu (pilha) */

static int nivel_afk(const Jogo *j, int i)
{
    int n = i ? j->afk_efic : j->afk_tempo;
    return n >= NAFK ? NAFK - 1 : n;
}

int jogo_afk_horas(const Jogo *j) { return AFK_HORAS[nivel_afk(j, 0)]; }
int jogo_afk_pct(const Jogo *j)
{
    int p = AFK_PCT[nivel_afk(j, 1)] + (int)rec_v(j, RC_OFFLINE, 30);
    return p > 90 ? 90 : p;
}

double jogo_afk_custo(const Jogo *j, int i)
{
    int n = nivel_afk(j, i);
    return n >= NAFK - 1 ? 0 : AFK_CUSTO[i ? 1 : 0][n];
}

int jogo_comprar_afk(Jogo *j, int i)
{
    double c = jogo_afk_custo(j, i);
    if (c <= 0 || j->ouro < c) { j->eventos |= EV_NEGADO; return 0; }
    j->ouro -= c;
    if (i) j->afk_efic = (uint8_t)(nivel_afk(j, 1) + 1);
    else j->afk_tempo = (uint8_t)(nivel_afk(j, 0) + 1);
    j->eventos |= EV_COMPRA;
    return 1;
}

void jogo_afk_por_hora(const Jogo *j, double *ouro, double *cristal, double *magma)
{
    Jogo c = *j;
    c.frenesi = c.bonus_t = c.calor = 0;               /* efeito passageiro: nao vale fora */
    double k = 3600.0 * jogo_afk_pct(j) / 100.0;
    *ouro = jogo_por_segundo(&c) * k;
    *cristal = jogo_cristal_por_segundo(&c) * k;
    *magma = jogo_lava_por_segundo(&c) * k;
}

/* ---------- missoes diarias ----------
   O dia e contado pela maior hora ja vista (j->visto), a mesma protecao do ganho offline: voltar o relogio
   nao da missoes novas. Cada missao mede um contador que so cresce (cliques, pepitas, criticos, maquinas
   compradas, tempo de jogo) menos o valor guardado na virada do dia, entao nada e perdido ao fechar o jogo.
   As 3 missoes do dia saem do numero do dia, sem precisar gravar quais sao. */
static double contador(const Jogo *j, int tipo)
{
    switch (tipo) {
    case M_CLIQUES: return j->cliques;
    case M_PEPITAS: return j->pepitas;
    case M_CRITICOS: return j->criticos;
    case M_MAQUINAS: return j->maq_compradas;
    default: return j->segundos;
    }
}

static const double META_MISSAO[NTIPOS_MISSAO] = { 500, 3, 30, 15, 600 };

static void tipos_do_dia(uint32_t d, int t[NMISSOES])
{
    int p[NTIPOS_MISSAO];
    for (int i = 0; i < NTIPOS_MISSAO; i++) p[i] = i;
    uint32_t x = d * 2654435761u + 12345u;
    for (int i = 0; i < NMISSOES; i++) {
        x = x * 1664525u + 1013904223u;
        int k = i + (int)((x >> 16) % (uint32_t)(NTIPOS_MISSAO - i));
        int tmp = p[i]; p[i] = p[k]; p[k] = tmp;
        t[i] = p[i];
    }
}

int jogo_missoes_ativas(const Jogo *j) { return j->dia != 0; }

void jogo_missao(const Jogo *j, int i, int *tipo, double *prog, double *meta)
{
    int t[NMISSOES];
    if (i < 0 || i >= NMISSOES) i = 0;
    tipos_do_dia(j->dia, t);
    double p = j->dia ? contador(j, t[i]) - j->dia_base[t[i]] : 0, m = META_MISSAO[t[i]];
    if (p < 0) p = 0;
    if (p > m) p = m;
    if (j->dia && (j->dia_feitas & (1 << i))) p = m;   /* cumprida fica cumprida */
    if (tipo) *tipo = t[i];
    if (prog) *prog = p;
    if (meta) *meta = m;
}

int jogo_missao_feita(const Jogo *j, int i) { return j->dia && (j->dia_feitas & (1 << i)); }

static void missoes_conferir(Jogo *j)
{
    if (!j->dia) return;
    for (int i = 0; i < NMISSOES; i++) {
        if (j->dia_feitas & (1 << i)) continue;
        double p, m;
        jogo_missao(j, i, NULL, &p, &m);
        if (p >= m) {
            j->dia_feitas |= (uint8_t)(1 << i);
            j->ultima_missao = i;
            j->eventos |= EV_MISSAO;
        }
    }
}

int jogo_bau_aberto(const Jogo *j) { return j->dia && (j->dia_feitas & 8); }
int jogo_bau_pronto(const Jogo *j) { return j->dia && (j->dia_feitas & 7) == 7 && !(j->dia_feitas & 8); }

int jogo_ciclo_hoje(const Jogo *j)
{
    uint32_t n = jogo_bau_aberto(j) ? j->seq : j->seq + 1;   /* sequencia contando o bau de hoje */
    return (int)((n - 1) % BAU_ESPECIAL_DIA) + 1;
}

void jogo_bau_previa(const Jogo *j, int escolha, Bau *b)
{
    memset(b, 0, sizeof *b);
    b->escolha = escolha ? 1 : 0;
    b->ciclo = jogo_ciclo_hoje(j);
    b->especial = b->ciclo == BAU_ESPECIAL_DIA;
    b->bonus = !b->especial && b->ciclo >= BAU_BONUS_DIA;
    double min = 0;
    if (b->especial) { b->barras = 3; min = 120; }               /* especial: as duas coisas */
    else if (b->escolha) b->barras = 1;
    else min = BAU_MIN * (b->bonus ? 1.25 : 1.0);
    if (min > 0) {
        Jogo c = *j;
        c.frenesi = c.bonus_t = c.calor = 0;                     /* efeito passageiro nao conta */
        b->segundos = min * 60.0;
        b->ouro = jogo_por_segundo(&c) * b->segundos;
        b->cristal = jogo_cristal_por_segundo(&c) * b->segundos;
        b->magma = jogo_lava_por_segundo(&c) * b->segundos;
        if (b->ouro < 500) b->ouro = 500;                        /* quem ainda nao tem maquinas ganha um empurrao */
    }
}

int jogo_bau_abrir(Jogo *j, int escolha, Bau *b)
{
    Bau tmp;
    if (!b) b = &tmp;
    if (!jogo_bau_pronto(j)) { j->eventos |= EV_NEGADO; return 0; }
    jogo_bau_previa(j, escolha, b);
    ganhar(j, b->ouro);
    j->cristal += b->cristal; j->cristal_total += b->cristal;
    j->magma += b->magma; j->magma_total += b->magma;
    j->barras += b->barras;
    j->dia_feitas |= 8;
    j->ultimo_ok = j->dia;
    j->seq++;
    j->eventos |= EV_PRESTIGIO;
    return 1;
}

/* a partir da hora vista, troca de dia: guarda os contadores e sorteia as novas missoes */
static void dia_atualizar(Jogo *j)
{
    if (j->visto < HORA_MIN) return;
    int64_t t = j->visto + DIA_FUSO;
    uint32_t d = (uint32_t)(t / 86400);
    if (d <= j->dia) return;
    if (j->seq && j->ultimo_ok + 1 < d) j->seq = 0;              /* faltou pelo menos um dia: a sequencia volta ao comeco */
    j->dia = d;
    j->dia_feitas = 0;
    for (int i = 0; i < NTIPOS_MISSAO; i++) j->dia_base[i] = contador(j, i);
    j->dia_nova = 1;
}

int64_t jogo_dia_restante(const Jogo *j)
{
    if (j->visto < HORA_MIN) return 0;
    int64_t t = j->visto + DIA_FUSO;
    return 86400 - t % 86400;
}

void jogo_marcar_hora(Jogo *j, int64_t agora)
{
    if (agora >= HORA_MIN && agora > j->visto) j->visto = agora;
    dia_atualizar(j);
}

int jogo_retorno(Jogo *j, int64_t agora, Retorno *r)
{
    memset(r, 0, sizeof *r);
    if (agora < HORA_MIN) return 0;                       /* relogio perdido: nao paga */
    int64_t antes = j->visto;
    if (antes < HORA_MIN) { j->visto = agora; dia_atualizar(j); return 0; } /* save sem hora: comeca agora */
    if (agora <= antes) return 0;                         /* data voltou: guarda a maior */
    j->visto = agora;
    dia_atualizar(j);
    int64_t fora = agora - antes;
    if (fora < 60) return 0;
    double limite = jogo_afk_horas(j) * 3600.0, t = (double)fora;
    r->segundos = t;
    r->limitado = t > limite;
    if (t > limite) t = limite;
    r->pagos = t;
    double ouro, cristal, magma;
    jogo_afk_por_hora(j, &ouro, &cristal, &magma);
    r->ouro = ouro * t / 3600.0;
    r->cristal = cristal * t / 3600.0;
    r->magma = magma * t / 3600.0;
    ganhar(j, r->ouro);
    j->cristal += r->cristal; j->cristal_total += r->cristal;
    j->magma += r->magma; j->magma_total += r->magma;
    if (r->ouro > 0 || r->cristal > 0 || r->magma > 0) j->offline_vezes++;
    conferir(j);
    return r->ouro > 0 || r->cristal > 0 || r->magma > 0;
}

/* ---------- salvamento ---------- */
static void p64(uint8_t **b, int64_t v)
{
    uint64_t u = (uint64_t)v;
    for (int i = 7; i >= 0; i--) *(*b)++ = (uint8_t)(u >> (8 * i));
}

static int64_t l64(const uint8_t **b)
{
    uint64_t u = 0;
    for (int i = 0; i < 8; i++) u = u << 8 | *(*b)++;
    return (int64_t)u;
}

static void p32(uint8_t **b, uint32_t v)
{
    for (int i = 24; i >= 0; i -= 8) *(*b)++ = (uint8_t)(v >> i);
}
static uint32_t l32(const uint8_t **b)
{
    uint32_t v = 0;
    for (int i = 0; i < 4; i++) v = v << 8 | *(*b)++;
    return v;
}
static void pd(uint8_t **b, double d)
{
    uint64_t u;
    memcpy(&u, &d, 8);
    p32(b, (uint32_t)(u >> 32));
    p32(b, (uint32_t)u);
}
static double ld(const uint8_t **b)
{
    uint64_t u = (uint64_t)l32(b) << 32;
    u |= l32(b);
    double d;
    memcpy(&d, &u, 8);
    return d >= 0 && d < 1e300 ? d : 0;
}
static uint32_t soma(const uint8_t *b, int n)
{
    uint32_t h = 2166136261u;
    while (n--) h = (h ^ *b++) * 16777619u;
    return h;
}

void jogo_serializar(const Jogo *j, uint8_t b[SAVE_TAM])
{
    uint8_t *p = b;
    p32(&p, 0x474F4C44u);          /* "GOLD" */
    p32(&p, 17);
    pd(&p, j->ouro); pd(&p, j->total_run); pd(&p, j->total_geral);
    pd(&p, j->cliques); pd(&p, j->criticos); pd(&p, j->pepitas); pd(&p, j->segundos);
    for (int i = 0; i < NGER_ANT; i++) p32(&p, (uint32_t)j->ger[i]);
    for (int i = 0; i < NPOD; i++) *p++ = j->pod[i];
    for (int i = 0; i < NCONQ_ANT; i++) *p++ = j->conq[i];
    p32(&p, j->barras);
    p32(&p, j->prestigios);
    *p++ = (uint8_t)((j->efeitos ? 1 : 0) | (j->musica ? 0 : 2));
    *p++ = (uint8_t)((j->vibracao ? 1 : 0) | (j->idioma ? 2 : 0));
    *p++ = j->macicas;
    pd(&p, j->cristal); pd(&p, j->cristal_total);
    for (int i = 0; i < NGER_ANT; i++) p32(&p, (uint32_t)j->gerc[i]);
    *p++ = j->mundo;
    for (int i = 0; i < NPODC; i++) *p++ = j->podc[i];
    pd(&p, j->magma); pd(&p, j->magma_total);
    for (int i = 0; i < NGER_ANT; i++) p32(&p, (uint32_t)j->gerl[i]);
    for (int i = 0; i < NPODL; i++) *p++ = j->podl[i];
    p64(&p, j->visto);
    *p++ = j->afk_tempo; *p++ = j->afk_efic;
    for (int i = 0; i < 9; i++) *p++ = j->clq[i];
    for (int i = 0; i < 3; i++) *p++ = j->dourado[i];
    for (int i = 0; i < 9; i++) *p++ = j->tiers[i];
    for (int i = 0; i < 6; i++) *p++ = j->extra[i];
    p32(&p, j->estrelas); p32(&p, j->ascensoes);
    pd(&p, j->cristal_base); pd(&p, j->magma_base);
    p32(&p, j->erupcoes); p32(&p, j->frenesis); p32(&p, j->offline_vezes); p32(&p, j->rank_vezes);
    for (int i = NCONQ_ANT; i < NCONQ; i++) *p++ = j->conq[i];
    p32(&p, j->dia); p32(&p, j->ultimo_ok); p32(&p, j->seq);
    *p++ = j->dia_feitas;
    for (int i = 0; i < NTIPOS_MISSAO; i++) pd(&p, j->dia_base[i]);
    pd(&p, j->maq_compradas);
    pd(&p, j->corais); pd(&p, j->corais_total);
    for (int i = 0; i < NGER_ANT; i++) p32(&p, (uint32_t)j->gerw[i]);
    for (int i = 0; i < NPODW; i++) *p++ = j->podw[i];
    pd(&p, j->astros); pd(&p, j->astros_total);
    for (int i = 0; i < NGER_ANT; i++) p32(&p, (uint32_t)j->gera[i]);
    for (int i = 0; i < NPODA; i++) *p++ = j->poda[i];
    for (int i = 0; i < 5; i++) *p++ = j->podx[i];
    for (int i = NGER_ANT; i < NGER; i++) {
        p32(&p, (uint32_t)j->ger[i]); p32(&p, (uint32_t)j->gerc[i]); p32(&p, (uint32_t)j->gerl[i]); p32(&p, (uint32_t)j->gerw[i]); p32(&p, (uint32_t)j->gera[i]);
    }
    p32(&p, soma(b, (int)(p - b)));
}

int jogo_carregar(Jogo *j, const uint8_t *b, int n)
{
    const uint32_t ver = n == SAVE_TAM ? 17u : n == SAVE_TAM_V16 ? 16u : n == SAVE_TAM_V15 ? 15u : n == SAVE_TAM_V14 ? 14u : n == SAVE_TAM_V13 ? 13u : n == SAVE_TAM_V12 ? 12u : n == SAVE_TAM_V11 ? 11u : n == SAVE_TAM_V10 ? 10u : n == SAVE_TAM_V9 ? 9u : n == SAVE_TAM_V8 ? 8u : n == SAVE_TAM_V7 ? 7u : n == SAVE_TAM_V6 ? 6u : n == SAVE_TAM_V5 ? 5u : n == SAVE_TAM_V4 ? 4u : n == SAVE_TAM_V3 ? 3u : n == SAVE_TAM_V2 ? 2u : n == SAVE_TAM_V1 ? 1u : 0u;
    if (!ver) return 0;
    memset(j->podx, 0, sizeof j->podx);
    for (int i = NGER_ANT; i < NGER; i++) j->ger[i] = j->gerc[i] = j->gerl[i] = j->gerw[i] = j->gera[i] = 0;
    j->astros = j->astros_total = 0; memset(j->gera, 0, sizeof j->gera); memset(j->poda, 0, sizeof j->poda);
    j->corais = j->corais_total = 0; memset(j->gerw, 0, sizeof j->gerw); memset(j->podw, 0, sizeof j->podw); memset(j->podw, 0, sizeof j->podw); memset(j->podw, 0, sizeof j->podw);
    const uint8_t *p = b, *fim = b + n - 4;
    if (l32(&p) != 0x474F4C44u) return 0;
    uint32_t versao = l32(&p);
    if (versao != ver || l32(&fim) != soma(b, n - 4)) return 0;
    j->ouro = ld(&p); j->total_run = ld(&p); j->total_geral = ld(&p);
    j->cliques = ld(&p); j->criticos = ld(&p); j->pepitas = ld(&p); j->segundos = ld(&p);
    for (int i = 0; i < NGER_ANT; i++) { uint32_t v = l32(&p); j->ger[i] = v > 999 ? 999 : (int)v; }
    for (int i = 0; i < NPOD; i++) j->pod[i] = *p++ != 0;
    for (int i = 0; i < NCONQ_ANT; i++) j->conq[i] = *p++ != 0;
    j->barras = l32(&p);
    j->prestigios = l32(&p);
    { uint8_t e = *p++; j->efeitos = (e & 1) != 0; j->musica = (e & 2) == 0; }
    j->idioma = (*p & 2) != 0;
    j->vibracao = (*p++ & 1) != 0;
    j->macicas = versao >= 2 ? *p++ : 0;
    if (j->macicas > NMACICA) j->macicas = NMACICA;
    if (versao >= 3) {
        j->cristal = ld(&p); j->cristal_total = ld(&p);
        for (int i = 0; i < NGER_ANT; i++) { uint32_t v = l32(&p); j->gerc[i] = v > 999 ? 999 : (int)v; }
        j->mundo = *p++;
        if (j->mundo > 4) j->mundo = 0;
        if (versao >= 4) for (int i = 0; i < NPODC; i++) j->podc[i] = *p++ != 0;
        if (versao >= 5) {
            j->magma = ld(&p); j->magma_total = ld(&p);
            for (int i = 0; i < NGER_ANT; i++) { uint32_t v = l32(&p); j->gerl[i] = v > 999 ? 999 : (int)v; }
            for (int i = 0; i < NPODL; i++) j->podl[i] = *p++ != 0;
        }
        if (versao >= 6) {
            j->visto = l64(&p);
            uint8_t t = *p++, e = *p++;
            j->afk_tempo = t >= NAFK ? NAFK - 1 : t;
            j->afk_efic = e >= NAFK ? NAFK - 1 : e;
        }
        if (versao >= 10)
            for (int i = 0; i < 6; i++) j->extra[i] = p[21 + i] > 10 ? 10 : p[21 + i];
        if (versao >= 9)
            for (int i = 0; i < 9; i++) j->tiers[i] = p[12 + i] > 100 ? 100 : p[12 + i];
        if (versao >= 8) {
            const uint8_t *d = p + 9;
            for (int i = 0; i < 3; i++) j->dourado[i] = d[i] > 100 ? 100 : d[i];
        }
        if (versao >= 7)
            for (int i = 0; i < 9; i++) { uint8_t v = *p++; j->clq[i] = v > jogo_clq_max(i % 3) ? (uint8_t)jogo_clq_max(i % 3) : v; }
        {   /* campos da Ascensao ficam depois de clq, dourado, tiers e extra */
            const uint8_t *q = p + (versao >= 8 ? 3 : 0) + (versao >= 9 ? 9 : 0) + (versao >= 10 ? 6 : 0);
            if (versao >= 11) {
                j->estrelas = l32(&q); j->ascensoes = l32(&q);
                j->cristal_base = ld(&q); j->magma_base = ld(&q);
                if (j->cristal_base < 0 || j->cristal_base > j->cristal_total) j->cristal_base = 0;
                if (j->magma_base < 0 || j->magma_base > j->magma_total) j->magma_base = 0;
                if (j->estrelas > 1000000u) j->estrelas = 1000000u;
            }
            if (versao >= 12) {
                j->erupcoes = l32(&q); j->frenesis = l32(&q); j->offline_vezes = l32(&q); j->rank_vezes = l32(&q);
                for (int i = NCONQ_ANT; i < NCONQ; i++) j->conq[i] = *q++ != 0;
            }
            if (versao >= 13) {
                j->dia = l32(&q); j->ultimo_ok = l32(&q); j->seq = l32(&q);
                j->dia_feitas = *q++ & 15;
                for (int i = 0; i < NTIPOS_MISSAO; i++) j->dia_base[i] = ld(&q);
                j->maq_compradas = ld(&q);
                if (versao >= 14) {
                    j->corais = ld(&q); j->corais_total = ld(&q);
                    for (int i = 0; i < NGER_ANT; i++) { uint32_t v = l32(&q); j->gerw[i] = v > 999 ? 999 : (int)v; }
                    for (int i = 0; i < NPODW; i++) j->podw[i] = *q++ != 0;
                    if (versao >= 15) {
                        j->astros = ld(&q); j->astros_total = ld(&q);
                        for (int i = 0; i < NGER_ANT; i++) { uint32_t v = l32(&q); j->gera[i] = v > 999 ? 999 : (int)v; }
                        for (int i = 0; i < NPODA; i++) j->poda[i] = *q++ != 0;
                        if (versao >= 16) for (int i = 0; i < 5; i++) j->podx[i] = *q++ & 7;
                        if (versao >= 17) for (int i = NGER_ANT; i < NGER; i++) {
                            int *d[5] = { &j->ger[i], &j->gerc[i], &j->gerl[i], &j->gerw[i], &j->gera[i] };
                            for (int w = 0; w < 5; w++) { uint32_t v = l32(&q); *d[w] = v > 999 ? 999 : (int)v; }
                        }
                    }
                }
                for (int i = 0; i < NTIPOS_MISSAO; i++)          /* base maior que o contador so vem de arquivo estragado */
                    if (j->dia_base[i] > contador(j, i)) j->dia_base[i] = contador(j, i);
                if (j->seq > 1000000u) j->seq = 1000000u;
            }
        }
        /* melhorador de clique removido: zera o que ja tinha sido comprado */
        memset(j->clq, 0, sizeof j->clq);
        memset(j->dourado, 0, sizeof j->dourado);
        memset(j->tiers, 0, sizeof j->tiers);
        memset(j->extra, 0, sizeof j->extra);
    }
    return 1;
}

void formatar(double v, char *s, int n)
{
    static const char *const suf_pt[] = { "", " mil", " mi", " bi", " tri", " qua", " qui", " sex", " sep", " oct", " non", " dec" };
    static const char *const suf_es[] = { "", " mil", " M", " mil M", " B", " mil B", " T", " mil T", " C", " mil C", " Qn", " mil Qn" };
    const char *const *suf = g_idioma ? suf_es : suf_pt;
    int k = 0;
    while (v >= 999.995 && k < 11) { v /= 1000; k++; }
    if (!k) snprintf(s, (size_t)n, "%d", (int)v);
    else if (v >= 1e6) snprintf(s, (size_t)n, "%s%s", TR("MUITO", "MUCHO"), suf[k]);
    else {
        snprintf(s, (size_t)n, "%.*f%s", v < 10 ? 2 : v < 100 ? 1 : 0, v, suf[k]);
        for (char *c = s; *c; c++) if (*c == '.') *c = ',';
    }
}
