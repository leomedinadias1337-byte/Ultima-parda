#include "engine.h"
#include "model.h"
#include <math.h>
#include <stdlib.h>
#include <string.h>

#define C(r,g,b) ((((uint32_t)(r)&255u)<<16) | (((uint32_t)(g)&255u)<<8) | ((uint32_t)(b)&255u))

static const FragmentSite sites[FRAGMENT_COUNT] = {
    {  34.0f, -18.0f, "ACAMPAMENTO", "Uma fogueira apagada e marcas de passos que terminam no nada." },
    { -44.0f, -27.0f, "PONTE DO RIACHO", "A agua passa por baixo da ponte. Ha um simbolo riscado na madeira." },
    {  70.0f,  54.0f, "TORRE DE VIGIA", "Do alto, a floresta parece repetir o mesmo caminho." },
    { -78.0f,  41.0f, "PEDREIRA", "As pedras foram empilhadas formando uma seta para o norte." },
    {  49.0f, 111.0f, "LAGO ESCURO", "O reflexo mostra uma figura que nao esta na margem." },
    {  -8.0f, -88.0f, "POSTO FLORESTAL", "O mapa de evacuacao foi arrancado da parede." },
    { 101.0f, -25.0f, "AREA DE CORTE", "Alguem marcou a rota de saida sobre um tronco." }
};

static const GraveSite graves[GRAVE_COUNT] = {
    { -116.0f, -112.0f, "CEMITERIO ANTIGO", "As datas foram raspadas da pedra." },
    { -118.0f, 118.0f, "TUMULO DO GUARDA", "O ultimo registro acaba nesta noite." },
    {   12.0f, 146.0f, "SEPULTURA SEM NOME", "A terra esta solta, sem pegadas." },
    {  121.0f,-108.0f, "MEMORIAL DA SERRA", "Quatro nomes. Cinco marcas de flores." },
    {  260.0f, 164.0f, "TUMULOS DOS OPERARIOS", "As placas tem o mesmo dia de falecimento." },
    { -344.0f,-158.0f, "VALA DAS FERRAMENTAS", "Ferramentas foram enterradas como se fossem pessoas." },
    {  198.0f, 334.0f, "CRUZ DO VALE", "Alguem visita este lugar todas as noites." },
    { -278.0f, 368.0f, "COVA DO VIGIA", "O uniforme esta dobrado sobre a terra." },
    {  342.0f,-310.0f, "MARCO SEM DATA", "A pedra foi colocada depois da floresta ser fechada." },
    {   38.0f,-365.0f, "ULTIMA SEPULTURA", "A assinatura na placa e igual a do seu contrato." }
};

/* Quatorze areas obrigatorias, mais um mirante opcional. A torre e a base. */
static const StoryArea story_areas[STORY_AREA_COUNT] = {
    {  34.0f,  -18.0f, "ACAMPAMENTO DOS VIGIAS", "Uma fogueira apagada e tres turnos anotados.", 1,  31.0f,  -25.0f },
    { -44.0f,  -27.0f, "PONTE DO RIACHO", "Marcas de pneus terminam no meio da agua.", 2, -44.0f,  -34.0f },
    { -78.0f,   41.0f, "PEDREIRA VELHA", "A parede de pedra esconde uma porta de servico.", 3, -82.0f,   34.0f },
    {  49.0f,  111.0f, "LAGO ESCURO", "O nivel da agua subiu depois do fechamento.", 4,  54.0f,  104.0f },
    {  -8.0f,  -88.0f, "POSTO FLORESTAL", "Relatorios foram arrancados dos arquivos.", 5, -13.0f,  -94.0f },
    { 101.0f,  -25.0f, "AREA DE CORTE", "As arvores foram marcadas antes da autorizacao.", 6, 106.0f,  -32.0f },
    { 210.0f,   80.0f, "VILA DOS OPERARIOS", "Todas as casas foram abandonadas ao mesmo tempo.", 7, 216.0f,   74.0f },
    {-210.0f,  150.0f, "CEMITERIO DA SERRA", "Os registros nao correspondem aos corpos.", 8,-204.0f,  143.0f },
    {-320.0f,   20.0f, "CAPELA DO VALE", "O livro de nomes foi substituido por paginas em branco.", 9,-314.0f,   13.0f },
    { 300.0f, -150.0f, "ESTACAO DE BOMBAS", "A agua foi desviada para uma tubulacao subterranea.",10, 294.0f, -158.0f },
    {   0.0f, -280.0f, "GALPAO DE ARQUIVOS", "Caixas catalogadas com datas que ainda nao chegaram.",11,   7.0f, -286.0f },
    { 330.0f,  220.0f, "DEPOSITO QUIMICO", "O inventario cita amostras humanas sem identificacao.",12, 324.0f,  213.0f },
    {-220.0f, -300.0f, "ESTUFA DE PESQUISA", "As plantas cresceram em solo trazido dos tumulos.",13,-214.0f, -307.0f },
    {   0.0f,  420.0f, "ANTENA NORTE", "A ultima transmissao foi gravada de dentro da torre.",14,   0.0f,  411.0f },
    {-380.0f,  300.0f, "MIRANTE DO VALE", "Uma vista opcional revela luzes em uma estrada inexistente.", 0,-372.0f,  294.0f }
};

/* Quarenta documentos em ordem cronologica, encontrados fisicamente no mundo. */
static const StoryLetter story_letters[STORY_LETTER_COUNT] = {
    {  29,-18,0,1,"CONTRATO DE VIGILANCIA","Fui contratado pela Companhia Vale Norte para permanecer na torre por quatorze dias. O trabalho e observar a mata, registrar luzes e manter o radio ligado. Nao devo procurar nada alem do que for solicitado." },
    {  35,-14,0,1,"MANUAL DO TURNO","As rondas devem seguir as trilhas sinalizadas. Se encontrar objetos pessoais, fotografe sem remover. A administracao recolhera o material ao fim do contrato." },
    {  39,-21,0,1,"RECADO DE ELIAS","Nao aceite a chave do porao. A torre nao e um posto de observacao comum. Eles querem saber quem entra e quem sai da floresta." },
    { -50,-27,1,2,"REGISTRO DA PONTE","O encarregado ouviu tres batidas vindas de baixo da ponte. Nao havia ninguem na agua. A ordem foi fechar o acesso e registrar como dano estrutural." },
    { -44,-22,1,2,"FITA TRANSCRITA","Voz ao fundo: 'Nao e a chuva. A agua esta devolvendo o que enterramos.' O gravador foi entregue sem a fita original." },
    { -38,-29,1,2,"ORDEM DE BLOQUEIO","A ponte deve permanecer fechada depois das dezoito horas. Nenhum funcionario esta autorizado a verificar o lado leste." },
    { -84,41,2,3,"PLANTA DA PEDREIRA","A escavacao foi interrompida ao encontrar uma parede lisa atras da rocha. A parede nao aparece em nenhuma planta anterior." },
    { -78,46,2,3,"DIARIO DO OPERADOR","O turno da noite retirou caixas sem etiqueta. O chefe disse que eram equipamentos, mas ouvi respiracao dentro de uma delas." },
    { -72,38,2,3,"AVISO RASGADO","Nao use explosivos perto da galeria. Ha uma sala do outro lado e alguem responde quando batemos." },
    {  44,110,3,4,"MEDICAO DO LAGO","A agua apresenta residuos de sedativo e metais. A coleta foi cancelada por ordem direta da diretoria." },
    {  49,116,3,4,"CARTA DE LUCIA","Vi meu irmao parado do outro lado do lago. Ele desapareceu ha seis meses. Quando chamei, a luz da margem apagou." },
    {  55,108,3,4,"FOTO SEM LEGENDA","No verso: 'A pessoa na agua nao e um reflexo. Ela esta olhando para quem fotografa.'" },
    { -14,-88,4,5,"RELATORIO DE EVACUACAO","A vila recebeu ordem de evacuacao, mas nao houve transporte. Os nomes foram retirados da lista antes da chegada dos onibus." },
    {  -8,-83,4,5,"CHAMADA DE RADIO","O posto pediu ajuda. A resposta foi: 'Mantenham o observador na torre. Nao mandem equipe de busca.'" },
    {  -2,-91,4,5,"ANOTACAO MEDICA","Os funcionarios apresentavam lapsos de memoria, perda de sono e a mesma frase repetida: 'A mata esta contando os dias.'" },
    {  95,-24,5,6,"MAPA DE CORTE","As arvores marcadas em vermelho formam um circulo em torno da torre. A autorizacao de corte foi assinada depois da obra." },
    { 101,-20,5,6,"RECIBO DE TRANSPORTE","Foram enviados dezesseis uniformes para a area. Apenas nove trabalhadores constam na folha de pagamento." },
    { 107,-29,5,6,"BILHETE DO MOTORISTA","Levei pessoas para o galpao. Na volta, o banco traseiro estava molhado e havia barro no teto do carro." },
    { 204,80,6,7,"CADERNO DA VILA","As casas foram esvaziadas em uma unica madrugada. As mesas ficaram postas e os relogios pararam na mesma hora." },
    { 210,85,6,7,"CARTA DE UMA MAE","Disseram que meu filho foi transferido. Ninguem sabe para onde. A cama dele ainda esta quente quando volto para casa." },
    { 217,75,6,7,"LISTA DE MORADORES","Vinte e tres pessoas foram removidas do cadastro. Nenhuma certidao de obito foi emitida." },
    {-216,150,7,8,"LIVRO DO CEMITERIO","Quatro sepulturas foram abertas antes da chegada dos corpos. As placas foram gravadas com nomes de pessoas vivas." },
    {-210,155,7,8,"RECIBO DA FUNERARIA","O pagamento veio da Companhia Vale Norte. O campo 'responsavel pelo enterro' contem o nome do diretor de campo." },
    {-203,143,7,8,"PAGINA ARRANCADA","O guarda Elias pediu para ser enterrado sem nome. Escreveu: 'Se me procurarem, nao estarei aqui.'" },
    {-326,20,8,9,"CONFISSAO","Vi homens entrando na capela com caixas. O pastor recebeu dinheiro para manter as portas fechadas e os sinos em silencio." },
    {-320,25,8,9,"LIVRO DE BATISMOS","As datas foram alteradas. Algumas criancas aparecem registradas antes de nascerem." },
    {-314,13,8,9,"ULTIMA ORACAO","Nao era uma coisa na floresta. Eram pessoas usando o medo para esconder o que faziam aqui." },
    { 294,-150,9,10,"DIAGRAMA DAS BOMBAS","A agua do lago foi desviada para tanques subterraneos. O fluxo nao abastece nenhuma comunidade conhecida." },
    { 300,-145,9,10,"ORDEM DE DESCARTE","Queimar os filtros, apagar os numeros de serie e negar qualquer contaminacao. A equipe deve deixar a estacao antes do amanhecer." },
    { 306,-158,9,10,"MENSAGEM DE VOZ","'Eles nao estao testando a agua. Estao tentando apagar os rastros de quem passou por ela.'" },
    {  -6,-280,10,11,"INDICE DE ARQUIVO","Os arquivos do projeto comecam onze anos antes da abertura da reserva. O primeiro nome da lista e o mesmo do meu supervisor." },
    {   0,-275,10,11,"FOLHA DE PONTO","O guarda Elias trabalhou aqui por quatorze dias. Seu ultimo turno termina exatamente no dia em que fui contratado." },
    { 324,220,11,12,"FICHA DE AMOSTRA","Amostra 06: solo de cova recente. Amostra 07: tecido de uniforme. Responsavel pela coleta: setor de vigilancia." },
    { 330,225,11,12,"RELATORIO INTERNO","A empresa sabia que havia funcionarios desaparecidos. O projeto continuou porque as ocorrencias foram classificadas como abandono de emprego." },
    {-226,-300,12,13,"CADERNO DA ESTUFA","As mudas foram plantadas sobre terra de sepulturas. Crescem rapidamente, mas suas raizes seguem o formato de dedos." },
    {-220,-295,12,13,"FOTOGRAFIA DE GRUPO","No verso, todos os funcionarios estao identificados. O homem que aparece ao fundo usa o mesmo casaco do meu supervisor." },
    {  -5,420,13,14,"TRANSCRICAO DA ANTENA","A voz confirma: a torre nunca foi apenas para vigiar a mata. O observador precisava registrar qualquer testemunha que encontrasse os arquivos." },
    {   0,414,13,14,"ORDEM FINAL","O contrato foi criado para me trazer ate aqui. O homem que me contratou esta na floresta. Ele sabe que encontrei as cartas." },
    {   7,423,13,14,"DIARIO DE ELIAS","Se voce chegou ate a antena, tire uma foto dele. O flash prova que ele existe. Depois corra. Nao tente negociar." },
    {   2,427,13,14,"CARTA SEM DESTINATARIO","O homem da fotografia e o diretor de campo. Ele apagou os registros, enterrou os trabalhadores e contratou novos vigias para observar a propria mentira." }
};

static Tree trees[MAX_TREES];
static int tree_count = 0;
static bool trees_ready = false;

/* Uniform grid for local tree collision queries. Trees are static after generation. */
#define TREE_GRID_CELL_SIZE 32.0f
#define TREE_GRID_MIN_X (-416.0f)
#define TREE_GRID_MIN_Z (-400.0f)
#define TREE_GRID_COLS 26
#define TREE_GRID_ROWS 28
#define TREE_GRID_CELLS (TREE_GRID_COLS*TREE_GRID_ROWS)
static int tree_grid_head[TREE_GRID_CELLS];
static int tree_grid_tail[TREE_GRID_CELLS];
static int tree_grid_next[MAX_TREES];
static int last_collision_candidates = 0;

static int tree_grid_coord(float value, float min_value, int count) {
    int cell=(int)floorf((value-min_value)/TREE_GRID_CELL_SIZE);
    if(cell<0)cell=0;
    if(cell>=count)cell=count-1;
    return cell;
}

static int tree_grid_index(int x_cell, int z_cell) {
    return z_cell*TREE_GRID_COLS+x_cell;
}
static Model cabin_model, car_model, tree_model, rock_model, road_model;
static bool models_attempted = false;

static void load_world_models(void) {
    if (models_attempted) return;
    models_attempted = true;
#ifdef SETE_XENON
    /* No Xbox 360 nao existe caminho relativo ("assets/...") para o fopen da libXenon:
       ele trava em FindDevice. Usa os modelos embutidos direto. */
    (void)model_load_builtin(&cabin_model,MODEL_BUILTIN_CABIN);
    (void)model_load_builtin(&car_model,MODEL_BUILTIN_CAR);
    (void)model_load_builtin(&tree_model,MODEL_BUILTIN_TREE);
    (void)model_load_builtin(&rock_model,MODEL_BUILTIN_ROCK);
    (void)model_load_builtin(&road_model,MODEL_BUILTIN_ROAD);
    return;
#endif
    /* Missing files are safe: every visual has a built-in procedural fallback. */
    if(!model_load_obj(&cabin_model,"assets/models/cabin.obj",0x00523A2Au))
        (void)model_load_builtin(&cabin_model,MODEL_BUILTIN_CABIN);
    if(!model_load_obj(&car_model,"assets/models/car.obj",0x00545D5Au))
        (void)model_load_builtin(&car_model,MODEL_BUILTIN_CAR);
    if(!model_load_obj(&tree_model,"assets/models/tree.obj",0x0027442Au))
        (void)model_load_builtin(&tree_model,MODEL_BUILTIN_TREE);
    if(!model_load_obj(&rock_model,"assets/models/rock.obj",0x00464A47u))
        (void)model_load_builtin(&rock_model,MODEL_BUILTIN_ROCK);
    if(!model_load_obj(&road_model,"assets/models/road_tile.obj",0x003B3934u))
        (void)model_load_builtin(&road_model,MODEL_BUILTIN_ROAD);
}

const FragmentSite *world_fragment_sites(void) { return sites; }
const GraveSite *world_grave_sites(void) { return graves; }
const StoryArea *world_story_areas(void) { return story_areas; }
const StoryLetter *world_story_letters(void) { return story_letters; }
int world_story_letter_count(void) { return STORY_LETTER_COUNT; }

float world_height(float x, float z) {
    float h = 1.45f*sinf(x*0.035f) + 1.85f*cosf(z*0.027f) + 0.95f*sinf((x+z)*0.052f);
    h += 0.55f*cosf((x-z)*0.081f);
    /* A low, shallow drainage channel meanders through the western forest. */
    float creek_x = -43.0f + 5.5f*sinf(z*0.025f);
    float d = fabsf(x-creek_x);
    if (d < 7.0f) h -= (1.0f-d/7.0f)*0.72f;
    /* Slightly raised natural banks around the lake. */
    float lake_d = sqrtf(sg_sq(x-49.0f)+sg_sq(z-111.0f));
    if(lake_d<19.0f) h -= (1.0f-lake_d/19.0f)*0.22f;
    return h;
}

float world_road_surface_height(float x, float z) {
    return world_height(x,z) + 0.52f;
}

static unsigned int rng_state = 0x51E7F00Du;
static unsigned int next_u32(void) {
    rng_state = rng_state * 1664525u + 1013904223u;
    return rng_state;
}
static float randf(float a, float b) {
    float t=(float)(next_u32() & 0x00ffffffu)/16777215.0f;
    return a+(b-a)*t;
}

static float dist_segment_sq(float px,float pz,float ax,float az,float bx,float bz) {
    float dx=bx-ax,dz=bz-az;
    float l=dx*dx+dz*dz;
    if(l<0.0001f)return sg_dist2(px,pz,ax,az);
    float t=((px-ax)*dx+(pz-az)*dz)/l;
    t=sg_clampf(t,0,1);
    return sg_dist2(px,pz,ax+dx*t,az+dz*t);
}

static void build_trees(void) {
    if(trees_ready)return;
    rng_state=0x51E7F00Du;
    tree_count=0;
    for(int i=0;i<TREE_GRID_CELLS;i++) {
        tree_grid_head[i]=-1;
        tree_grid_tail[i]=-1;
    }
    for(int i=0;i<MAX_TREES;i++)tree_grid_next[i]=-1;
    int attempts=0;
    int road_count=0;
    const RoadSeg *rs=world_roads(&road_count);
    while(tree_count<MAX_TREES && attempts<MAX_TREES*34) {
        attempts++;
        float x=randf(-405.0f,405.0f), z=randf(-390.0f,475.0f);
        bool safe=false;
        /* Landmarks and the cabin keep a readable clearing. */
        if(sg_dist2(x,z,0,0)<22.0f*22.0f) safe=true;
        if(sg_dist2(x,z,70.0f,54.0f)<19.0f*19.0f) safe=true;
        if(sg_dist2(x,z,0,18)<11.0f*11.0f) safe=true;
        if(sg_dist2(x,z,0,158)<15.0f*15.0f) safe=true;
        for(int i=0;i<FRAGMENT_COUNT;i++)
            if(sg_dist2(x,z,sites[i].x,sites[i].z)<12.5f*12.5f) safe=true;
        for(int i=0;i<GRAVE_COUNT;i++)
            if(sg_dist2(x,z,graves[i].x,graves[i].z)<11.5f*11.5f) safe=true;
        for(int i=0;i<STORY_AREA_COUNT;i++)
            if(sg_dist2(x,z,story_areas[i].x,story_areas[i].z)<14.0f*14.0f ||
               sg_dist2(x,z,story_areas[i].evidence_x,story_areas[i].evidence_z)<7.0f*7.0f) safe=true;
        /* A full road-width + shoulder margin prevents trees on the driving lane. */
        for(int i=0;i<road_count&&!safe;i++) {
            float clear=rs[i].w*0.5f+3.15f;
            if(dist_segment_sq(x,z,rs[i].ax,rs[i].az,rs[i].bx,rs[i].bz)<clear*clear)
                safe=true;
        }
        if(safe)continue;
        Tree *t=&trees[tree_count++];
        t->x=x; t->z=z;
        /* Terrain height is static: cache it once instead of evaluating four trig
           functions for every visible tree on every rendered frame. */
        t->ground_y=world_height(x,z);
        t->height=randf(6.0f,11.0f);
        t->radius=randf(1.35f,2.45f);
        t->seed=next_u32();
        int tree_index=tree_count-1;
        int cx=tree_grid_coord(t->x,TREE_GRID_MIN_X,TREE_GRID_COLS);
        int cz=tree_grid_coord(t->z,TREE_GRID_MIN_Z,TREE_GRID_ROWS);
        int cell=tree_grid_index(cx,cz);
        if(tree_grid_head[cell]<0)tree_grid_head[cell]=tree_index;
        else tree_grid_next[tree_grid_tail[cell]]=tree_index;
        tree_grid_tail[cell]=tree_index;
    }
    trees_ready=true;
}

const Tree *world_tree_list(int *count) {
    build_trees();
    if(count) *count=tree_count;
    return trees;
}

bool world_resolve_tree_collisions(float *x, float *z, float actor_radius) {
    bool collided=false;
    if(!x||!z||actor_radius<=0.0f)return false;
    build_trees();
    last_collision_candidates=0;
    /* The largest tree contributes less than 0.5 world units to the radius. */
    float query_radius=actor_radius+0.50f;
    /* Avoid clamping far-away actors into an edge bucket. */
    if(*x<TREE_GRID_MIN_X-query_radius ||
       *x>TREE_GRID_MIN_X+TREE_GRID_COLS*TREE_GRID_CELL_SIZE+query_radius ||
       *z<TREE_GRID_MIN_Z-query_radius ||
       *z>TREE_GRID_MIN_Z+TREE_GRID_ROWS*TREE_GRID_CELL_SIZE+query_radius)
        return false;
    int cell_range=(int)ceilf(query_radius/TREE_GRID_CELL_SIZE);
    if(cell_range<1)cell_range=1;

    /* Three local passes retain the old overlap-resolution behavior without
       walking all 8,400 trees when the actor is standing in one small area. */
    for(int pass=0;pass<3;pass++) {
        int center_x=tree_grid_coord(*x,TREE_GRID_MIN_X,TREE_GRID_COLS);
        int center_z=tree_grid_coord(*z,TREE_GRID_MIN_Z,TREE_GRID_ROWS);
        int min_x=center_x-cell_range, max_x=center_x+cell_range;
        int min_z=center_z-cell_range, max_z=center_z+cell_range;
        if(min_x<0)min_x=0;
        if(min_z<0)min_z=0;
        if(max_x>=TREE_GRID_COLS)max_x=TREE_GRID_COLS-1;
        if(max_z>=TREE_GRID_ROWS)max_z=TREE_GRID_ROWS-1;
        for(int cz=min_z;cz<=max_z;cz++) {
            for(int cx=min_x;cx<=max_x;cx++) {
                int cell=tree_grid_index(cx,cz);
                for(int i=tree_grid_head[cell];i>=0;i=tree_grid_next[i]) {
                    const Tree *t=&trees[i];
                    last_collision_candidates++;
                    float dx=*x-t->x, dz=*z-t->z;
                    float min_dist=t->radius*0.20f+actor_radius;
                    float d2=dx*dx+dz*dz;
                    if(d2<min_dist*min_dist) {
                        float d=sqrtf(d2);
                        if(d<0.0001f) {
                            float a=(float)(t->seed&65535u)*(2.0f*PI_F/65535.0f);
                            dx=cosf(a); dz=sinf(a); d=1.0f;
                        }
                        *x=t->x+(dx/d)*min_dist;
                        *z=t->z+(dz/d)*min_dist;
                        collided=true;
                    }
                }
            }
        }
    }
    return collided;
}

int world_last_collision_candidates(void) {
    return last_collision_candidates;
}

static void quad(Renderer *r, Vec3 a, Vec3 b, Vec3 c, Vec3 d, uint32_t color) {
    renderer_triangle(r,a,b,c,color);
    renderer_triangle(r,a,c,d,color);
}

static void beam(Renderer *r, Vec3 a, Vec3 b, float thickness, uint32_t color) {
    renderer_line3(r,a,b,thickness*0.5f,color);
}

static void render_terrain(Renderer *r) {
    const int nx=72, nz=76;
    const float minx=-430.0f,maxx=430.0f,minz=-420.0f,maxz=500.0f;
    for(int iz=0;iz<nz;iz++) {
        float z0=minz+(maxz-minz)*(float)iz/(float)nz;
        float z1=minz+(maxz-minz)*(float)(iz+1)/(float)nz;
        for(int ix=0;ix<nx;ix++) {
            float x0=minx+(maxx-minx)*(float)ix/(float)nx;
            float x1=minx+(maxx-minx)*(float)(ix+1)/(float)nx;
            Vec3 center=sg_v3((x0+x1)*0.5f,world_height((x0+x1)*0.5f,(z0+z1)*0.5f),(z0+z1)*0.5f);
            if(!renderer_sphere_visible(r,center,8.5f,142.0f))continue;
            Vec3 a=sg_v3(x0,world_height(x0,z0),z0);
            Vec3 b=sg_v3(x1,world_height(x1,z0),z0);
            Vec3 c=sg_v3(x1,world_height(x1,z1),z1);
            Vec3 d=sg_v3(x0,world_height(x0,z1),z1);
            float variation=sinf((x0+x1+z0+z1)*0.071f) + 0.45f*cosf((x0-z0)*0.093f);
            int green=(int)(63.0f+variation*8.0f);
            int red=(int)(29.0f+variation*4.0f);
            int blue=(int)(34.0f+variation*6.0f);
            uint32_t col=C(red,green,blue);
            quad(r,a,b,c,d,col);
        }
    }
}

static const RoadSeg roads[] = {
    /* Estrada de chegada: longa, sinuosa e termina no posto da torre. */
    {70,470,85,447,5.4f},{85,447,93,421,5.4f},{93,421,92,395,5.2f},
    {92,395,80,370,5.2f},{80,370,64,345,5.1f},{64,345,59,320,5.1f},
    {59,320,65,295,5.0f},{65,295,78,270,5.0f},{78,270,82,245,5.0f},
    {82,245,71,221,5.0f},{71,221,55,198,5.0f},{55,198,48,174,5.0f},
    {48,174,56,150,4.9f},{56,150,70,130,4.9f},{70,130,77,112,4.8f},
    {77,112,75,92,4.8f},{75,92,70,62,4.8f},
    /* Rede central de trilhas curvas entre os setores investigados. */
    {70,54,54,22,4.4f},{54,22,34,-18,4.2f},{34,-18,6,-25,4.1f},{6,-25,-20,-39,4.0f},{-20,-39,-44,-27,4.0f},
    {-44,-27,-59,-5,4.1f},{-59,-5,-78,41,4.0f},{-78,41,-38,76,4.1f},{-38,76,8,92,4.0f},{8,92,49,111,4.2f},
    {49,111,26,65,4.0f},{26,65,7,15,4.0f},{7,15,-8,-35,4.0f},{-8,-35,-8,-88,4.2f},
    {-8,-88,28,-65,4.0f},{28,-65,67,-48,4.0f},{67,-48,101,-25,4.0f},
    {101,-25,132,5,4.2f},{132,5,174,42,4.2f},{174,42,210,80,4.3f},
    {210,80,175,119,4.0f},{175,119,115,147,4.0f},{115,147,38,160,4.0f},{38,160,-80,169,4.0f},{-80,169,-210,150,4.1f},
    {-210,150,-252,112,4.0f},{-252,112,-290,64,4.0f},{-290,64,-320,20,4.1f},
    {-320,20,-286,-42,4.0f},{-286,-42,-231,-92,4.0f},{-231,-92,-158,-125,4.0f},{-158,-125,-80,-156,4.0f},{-80,-156,-8,-88,4.0f},
    {210,80,250,14,4.0f},{250,14,276,-70,4.0f},{276,-70,300,-150,4.2f},
    {300,-150,238,-205,4.0f},{238,-205,150,-247,4.0f},{150,-247,75,-275,4.0f},{75,-275,0,-280,4.2f},
    {0,-280,72,-224,4.0f},{72,-224,170,-149,4.0f},{170,-149,260,-30,4.0f},{260,-30,310,92,4.0f},{310,92,330,220,4.2f},
    {330,220,267,260,4.0f},{267,260,190,267,4.0f},{190,267,111,241,4.0f},{111,241,30,180,4.0f},
    {30,180,-61,105,4.0f},{-61,105,-148,10,4.0f},{-148,10,-220,-92,4.0f},{-220,-92,-220,-300,4.2f},
    {-220,-300,-155,-340,4.0f},{-155,-340,-82,-371,4.0f},{-82,-371,0,-380,4.0f},{0,-380,18,-368,3.8f},{18,-368,38,-365,3.8f},
    {0,-380,-5,-80,4.0f},{-5,-80,0,-190,4.0f},{0,-190,0,-280,4.0f},
    /* Caminho final para a antena e trilhas curtas para os cemiterios. */
    {0,-280,-42,-101,4.0f},{-42,-101,-74,80,4.0f},{-74,80,-12,260,4.0f},{-12,260,0,420,4.3f},
    {70,54,155,80,4.0f},{155,80,250,170,4.0f},{250,170,260,164,3.4f},
    {-80,-156,-116,-112,3.4f},{-210,150,-118,118,3.4f},{49,111,12,146,3.4f},
    {300,-150,121,-108,3.4f},{210,80,260,164,3.4f},{-220,-92,-344,-158,3.4f},
    {330,220,198,334,3.4f},{-220,-300,-278,368,3.4f},{300,-150,342,-310,3.4f},{0,-380,38,-365,3.4f},
    {-320,20,-351,82,3.6f},{-351,82,-365,160,3.6f},{-365,160,-380,240,3.6f},{-380,240,-380,300,3.6f}
};

const RoadSeg *world_roads(int *count) {
    if(count) *count=(int)(sizeof(roads)/sizeof(roads[0]));
    return roads;
}

/* Ponto da estrada: fica 0,52 m acima do terreno, vertex a vertex. */
static Vec3 road_pt(float x,float z) {
    return sg_v3(x,world_road_surface_height(x,z),z);
}

static void draw_road_model_tile(Renderer *r,float cx,float cz,float width,float length,float yaw) {
    float cy=cosf(yaw), sy=sinf(yaw);
    for(int i=0;i<road_model.triangle_count;i++) {
        const ModelTriangle *t=&road_model.triangles[i];
        Vec3 src[3]={t->a,t->b,t->c}, dst[3];
        for(int k=0;k<3;k++) {
            float lx=src[k].x*width, lz=src[k].z*length;
            float wx=cx+lx*cy+lz*sy;
            float wz=cz-lx*sy+lz*cy;
            dst[k]=sg_v3(wx,world_road_surface_height(wx,wz)+src[k].y,wz);
        }
        renderer_triangle(r,dst[0],dst[1],dst[2],t->color);
    }
}

static void render_road_segment(Renderer *r,float ax,float az,float bx,float bz,float width) {
    float dx=bx-ax,dz=bz-az;
    float len=sqrtf(dx*dx+dz*dz); if(len<0.1f)return;
    Vec3 mid=sg_v3((ax+bx)*0.5f,world_height((ax+bx)*0.5f,(az+bz)*0.5f),(az+bz)*0.5f);
    if(!renderer_sphere_visible(r,mid,len*0.52f+width,116.0f))return;
    float px=-dz/len*width*0.5f,pz=dx/len*width*0.5f;
    /* Short, terrain-conforming pieces avoid gaps on slopes. */
    int n=(int)(len/2.0f)+1;
    for(int i=0;i<n;i++) {
        float t0=(float)i/(float)n, t1=(float)(i+1)/(float)n;
        float x0=sg_lerp(ax,bx,t0), z0=sg_lerp(az,bz,t0);
        float x1=sg_lerp(ax,bx,t1), z1=sg_lerp(az,bz,t1);
        float cx=(x0+x1)*0.5f, cz=(z0+z1)*0.5f;
        float piece_len=sqrtf(sg_dist2(x0,z0,x1,z1));
        if(road_model.loaded) {
            draw_road_model_tile(r,cx,cz,width,piece_len,atan2f(dx,dz));
        } else {
            quad(r,road_pt(x0+px,z0+pz),road_pt(x0-px,z0-pz),
                 road_pt(x1-px,z1-pz),road_pt(x1+px,z1+pz),C(63,56,44));
        }
        /* Fine, broken center markings reinforce the road at night. */
        if(i%4==1) {
            Vec3 m0=sg_v3(x0,world_road_surface_height(x0,z0)+0.035f,z0);
            Vec3 m1=sg_v3(x1,world_road_surface_height(x1,z1)+0.035f,z1);
            beam(r,m0,m1,0.035f,C(64,57,43));
        }
    }
}

static void render_trails(Renderer *r) {
    int n;
    const RoadSeg *rs=world_roads(&n);
    for(int i=0;i<n;i++) render_road_segment(r,rs[i].ax,rs[i].az,rs[i].bx,rs[i].bz,rs[i].w);
}

static void render_creek(Renderer *r) {
    /* Meandering, shallow water ribbon in the west. */
    for(int i=0;i<18;i++) {
        float z0=-110.0f+i*9.2f, z1=z0+9.4f;
        float zc=(z0+z1)*0.5f;
        Vec3 creek_center=sg_v3(-43.0f,world_height(-43.0f,zc),zc);
        if(!renderer_sphere_visible(r,creek_center,7.0f,90.0f))continue;
        float x0=-43.0f+5.5f*sinf(z0*0.025f), x1=-43.0f+5.5f*sinf(z1*0.025f);
        float w=2.0f;
        Vec3 a=sg_v3(x0-w,world_height(x0-w,z0)+0.11f,z0);
        Vec3 b=sg_v3(x0+w,world_height(x0+w,z0)+0.11f,z0);
        Vec3 c=sg_v3(x1+w,world_height(x1+w,z1)+0.11f,z1);
        Vec3 d=sg_v3(x1-w,world_height(x1-w,z1)+0.11f,z1);
        quad(r,a,b,c,d,C(25,53,62));
    }
    /* Lake surface is a broad, low polygonal oval. */
    float cx=49.0f,cz=111.0f,rx=15.0f,rz=10.0f;
    Vec3 lake_center=sg_v3(cx,world_height(cx,cz),cz);
    if(!renderer_sphere_visible(r,lake_center,19.0f,100.0f))return;
    Vec3 center=sg_v3(cx,world_height(cx,cz)+0.15f,cz);
    for(int i=0;i<12;i++) {
        float a0=(float)i*2*PI_F/12, a1=(float)(i+1)*2*PI_F/12;
        Vec3 p0=sg_v3(cx+cosf(a0)*rx,center.y+0.03f,cz+sinf(a0)*rz);
        Vec3 p1=sg_v3(cx+cosf(a1)*rx,center.y+0.03f,cz+sinf(a1)*rz);
        renderer_triangle(r,center,p0,p1,C(22,48,58));
    }
}

static void render_tree(Renderer *r,const Tree *t,float d2) {
    float dist=sqrtf(d2);
    float ground=world_height(t->x,t->z);
    float h=t->height, rad=t->radius;
    uint32_t bark=(t->seed&1u)?C(55,40,31):C(68,49,37);
    uint32_t leaf=(t->seed&2u)?C(30,61,37):C(36,70,42);
    uint32_t leaf2=(t->seed&4u)?C(43,76,44):C(27,55,34);
    if((dist<34.0f || !r->culling_enabled) && tree_model.loaded) {
        float sx=rad/1.90f, sy=h/7.65f;
        Vec3 origin=sg_v3(t->x,model_ground_y(&tree_model,ground,sy),t->z);
        float yaw=(float)(t->seed&1023u)*(2.0f*PI_F/1023.0f);
        model_draw(r,&tree_model,origin,sg_v3(sx,sy,sx),yaw);
        return;
    }
    if(dist<34.0f || !r->culling_enabled) {
        renderer_cylinder(r,t->x,ground,t->z,rad*0.20f,h*0.38f,bark,8);
        renderer_cone(r,t->x,ground+h*0.16f,t->z,rad,h*0.50f,leaf,8);
        renderer_cone(r,t->x,ground+h*0.40f,t->z,rad*0.76f,h*0.43f,leaf2,7);
        renderer_cone(r,t->x,ground+h*0.62f,t->z,rad*0.50f,h*0.38f,leaf,6);
    } else if(dist<78.0f) {
        /* Mid LOD: one faceted crown and a short trunk. */
        renderer_cylinder(r,t->x,ground,t->z,rad*0.18f,h*0.30f,bark,5);
        renderer_cone(r,t->x,ground+h*0.22f,t->z,rad*0.94f,h*0.72f,leaf,6);
    } else {
        /* Far silhouette LOD, safely beyond the near field to avoid visible popping. */
        renderer_cone(r,t->x,ground,t->z,rad*0.92f,h*0.92f,leaf2,4);
    }
}

static void render_underbrush(Renderer *r) {
    for(int i=0;i<tree_count;i++) {
        const Tree *t=&trees[i];
        if((t->seed%3u)!=0u)continue;
        float d2=sg_dist2(t->x,t->z,r->camera.x,r->camera.z);
        if(d2>38.0f*38.0f)continue;
        float y=world_height(t->x,t->z);
        if(!renderer_sphere_visible(r,sg_v3(t->x,y+0.4f,t->z),1.5f,42.0f))continue;
        float ox=((float)((t->seed>>8)&255u)/255.0f-0.5f)*2.2f;
        float oz=((float)((t->seed>>16)&255u)/255.0f-0.5f)*2.2f;
        float scale=0.45f+(float)(t->seed%5u)*0.12f;
        uint32_t leaf=(t->seed&8u)?C(47,78,45):C(36,66,40);
        renderer_cone(r,t->x+ox,y,t->z+oz,scale,0.8f+scale*0.45f,leaf,5);
        if((t->seed&16u)!=0u)
            renderer_cone(r,t->x-ox*0.6f,y,t->z+oz*0.7f,scale*0.65f,0.65f, C(52,83,48),5);
    }
}

static void render_cabin(Renderer *r,const Game *g) {
    float x=0.0f,z=0.0f,y=world_height(0,0);
    uint32_t timber=C(63,42,31), dark=C(31,23,21), trim=C(88,61,40);
    load_world_models();
    if(!renderer_sphere_visible(r,sg_v3(0,y+2.0f,0),10.5f,90.0f))return;

    /* Flat, continuous floor; the shell mesh has a real door opening. */
    renderer_box(r,sg_v3(x,y+0.12f,z),sg_v3(13.1f,0.20f,9.1f),C(48,35,27));
    if(cabin_model.loaded) {
        Vec3 origin=sg_v3(0,model_ground_y(&cabin_model,y,1.0f),0);
        model_draw(r,&cabin_model,origin,sg_v3(1,1,1),0.0f);
    } else {
        /* Fallback outer shell: openings match the movement collision planes. */
        renderer_box(r,sg_v3(0,y+1.7f,-4.72f),sg_v3(13.4f,3.0f,0.30f),timber);
        renderer_box(r,sg_v3(-6.62f,y+1.7f,0),sg_v3(0.30f,3.0f,9.4f),timber);
        renderer_box(r,sg_v3(6.62f,y+1.7f,0),sg_v3(0.30f,3.0f,9.4f),timber);
        renderer_box(r,sg_v3(-4.0f,y+1.7f,4.72f),sg_v3(5.3f,3.0f,0.30f),timber);
        renderer_box(r,sg_v3(4.0f,y+1.7f,4.72f),sg_v3(5.3f,3.0f,0.30f),timber);
        renderer_box(r,sg_v3(0,y+2.94f,4.72f),sg_v3(2.7f,0.5f,0.30f),timber);
        Vec3 rb=sg_v3(0,y+4.48f,-5.15f), rf=sg_v3(0,y+4.48f,5.15f);
        quad(r,sg_v3(-7.2f,y+3.1f,-5.15f),rb,rf,sg_v3(-7.2f,y+3.1f,5.15f),C(38,32,29));
        quad(r,sg_v3(7.2f,y+3.1f,-5.15f),sg_v3(7.2f,y+3.1f,5.15f),rf,rb,C(43,35,31));
    }

    /* Interior partition: gaps line up with the collision-safe doorways. */
    renderer_box(r,sg_v3(-5.35f,y+1.36f,-1.50f),sg_v3(2.45f,2.55f,0.13f),timber);
    renderer_box(r,sg_v3(0.0f,y+1.36f,-1.50f),sg_v3(4.0f,2.55f,0.13f),timber);
    renderer_box(r,sg_v3(5.35f,y+1.36f,-1.50f),sg_v3(2.45f,2.55f,0.13f),timber);
    renderer_box(r,sg_v3(0.0f,y+1.34f,-2.08f),sg_v3(0.13f,2.5f,1.05f),timber);
    renderer_box(r,sg_v3(0.0f,y+1.34f,-4.05f),sg_v3(0.13f,2.5f,1.05f),timber);
    renderer_box(r,sg_v3(-4.70f,y+1.34f,-2.05f),sg_v3(0.12f,2.5f,1.08f),timber);
    renderer_box(r,sg_v3(-4.70f,y+1.34f,-4.08f),sg_v3(0.12f,2.5f,1.05f),timber);

    /* Door frame and the same hinged leaf used by the interaction logic. */
    renderer_box(r,sg_v3(-1.34f,y+1.32f,4.92f),sg_v3(0.12f,2.55f,0.18f),trim);
    renderer_box(r,sg_v3(1.34f,y+1.32f,4.92f),sg_v3(0.12f,2.55f,0.18f),trim);
    renderer_box(r,sg_v3(0,y+2.62f,4.92f),sg_v3(2.78f,0.14f,0.18f),trim);
    if(g->door_open) {
        renderer_box(r,sg_v3(-2.05f,y+1.28f,5.02f),sg_v3(0.12f,2.42f,2.1f),dark);
    } else {
        renderer_box(r,sg_v3(0,y+1.28f,5.02f),sg_v3(2.42f,2.42f,0.13f),C(42,28,23));
        renderer_box(r,sg_v3(0.76f,y+1.28f,5.11f),sg_v3(0.08f,0.12f,0.06f),C(143,104,56));
    }

    /* Basic furniture; every base rests above the floor and clears wall planes. */
    renderer_box(r,sg_v3(-0.55f,y+0.25f,1.15f),sg_v3(4.8f,0.06f,3.0f),C(38,34,29));
    renderer_box(r,sg_v3(-0.55f,y+0.53f,1.05f),sg_v3(2.0f,0.48f,1.0f),C(61,43,31));
    renderer_box(r,sg_v3(-0.55f,y+0.80f,1.05f),sg_v3(2.1f,0.08f,1.1f),C(79,57,39));
    renderer_box(r,sg_v3(2.3f,y+0.72f,0.55f),sg_v3(1.25f,1.2f,0.12f),C(61,44,31));
    renderer_box(r,sg_v3(2.3f,y+1.34f,0.55f),sg_v3(1.35f,0.08f,0.95f),C(111,80,48));
    renderer_box(r,sg_v3(2.3f,y+1.39f,0.55f),sg_v3(0.50f,0.025f,0.64f),C(178,164,127));

    /* Kitchenette left / rear. */
    renderer_box(r,sg_v3(-3.1f,y+0.68f,-3.42f),sg_v3(2.8f,1.1f,0.92f),C(52,39,30));
    renderer_box(r,sg_v3(-3.1f,y+1.28f,-3.42f),sg_v3(2.92f,0.10f,1.02f),C(91,76,57));
    renderer_box(r,sg_v3(-3.78f,y+1.36f,-3.42f),sg_v3(0.66f,0.035f,0.56f),C(20,31,32));
    renderer_box(r,sg_v3(-5.90f,y+1.20f,-2.42f),sg_v3(0.82f,2.25f,1.15f),C(54,59,55));

    /* Bed and wardrobe right / rear. */
    renderer_box(r,sg_v3(3.65f,y+0.38f,-3.10f),sg_v3(3.1f,0.35f,2.35f),C(51,37,29));
    renderer_box(r,sg_v3(3.65f,y+0.62f,-3.10f),sg_v3(2.95f,0.18f,2.2f),C(96,91,77));
    renderer_box(r,sg_v3(3.65f,y+0.76f,-3.85f),sg_v3(0.96f,0.18f,0.60f),C(133,126,108));
    /* Foto antiga semi-escondida sob o travesseiro: o flash revela o supervisor. */
    renderer_box(r,sg_v3(4.25f,y+0.875f,-2.78f),sg_v3(0.72f,0.025f,0.52f),C(205,197,171));
    renderer_box(r,sg_v3(4.25f,y+0.892f,-2.78f),sg_v3(0.53f,0.012f,0.30f),C(113,104,87));
    renderer_box(r,sg_v3(4.25f,y+0.903f,-2.78f),sg_v3(0.18f,0.012f,0.22f),C(52,62,53));
    renderer_line3(r,sg_v3(4.00f,y+0.915f,-2.78f),sg_v3(4.48f,y+0.915f,-2.78f),0.025f,C(104,34,29));
    renderer_box(r,sg_v3(5.85f,y+1.18f,-2.15f),sg_v3(0.82f,2.2f,1.1f),C(52,37,27));
    renderer_box(r,sg_v3(5.85f,y+2.30f,-2.15f),sg_v3(0.9f,0.12f,1.2f),C(75,52,35));

    /* Final dressing: radio, clock, evidence shelf, lamp and a pinned forest map. */
    renderer_box(r,sg_v3(-5.72f,y+2.12f,-1.10f),sg_v3(1.15f,0.62f,0.52f),C(39,44,41));
    renderer_box(r,sg_v3(-5.72f,y+2.45f,-0.80f),sg_v3(0.48f,0.08f,0.05f),C(173,153,105));
    renderer_box(r,sg_v3(5.95f,y+2.20f,0.25f),sg_v3(0.10f,0.78f,0.72f),C(84,75,60));
    renderer_box(r,sg_v3(5.88f,y+2.20f,0.25f),sg_v3(0.04f,0.54f,0.48f),C(183,171,139));
    renderer_box(r,sg_v3(-3.1f,y+2.3f,-4.55f),sg_v3(2.5f,0.12f,0.20f),C(89,65,44));
    for(int k=0;k<3;k++)renderer_box(r,sg_v3(-4.0f+k*0.85f,y+2.56f,-4.52f),sg_v3(0.62f,0.36f,0.06f),C(136,117,83));
    renderer_box(r,sg_v3(2.3f,y+2.72f,-0.35f),sg_v3(0.18f,0.34f,0.18f),C(166,143,92));

    /* Porch sits fully outside the threshold; road ends before its steps. */
    renderer_box(r,sg_v3(0,y+0.22f,6.00f),sg_v3(3.8f,0.30f,1.55f),C(51,37,28));
    renderer_box(r,sg_v3(0,y+0.09f,6.72f),sg_v3(4.2f,0.18f,0.45f),C(63,45,32));
    beam(r,sg_v3(-2.15f,y+0.50f,6.5f),sg_v3(-2.15f,y+0.95f,6.5f),0.10f,trim);
    beam(r,sg_v3(2.15f,y+0.50f,6.5f),sg_v3(2.15f,y+0.95f,6.5f),0.10f,trim);
    beam(r,sg_v3(-2.15f,y+0.95f,6.5f),sg_v3(2.15f,y+0.95f,6.5f),0.09f,trim);
}

static void render_site(Renderer *r,int i) {
    const StoryArea *s=&story_areas[i];
    float x=s->x,z=s->z,y=world_height(x,z);
    float site_dist=sqrtf(sg_dist2(x,z,r->camera.x,r->camera.z));
    if(site_dist>150.0f || !renderer_sphere_visible(r,sg_v3(x,y+2.0f,z),16.0f,155.0f))return;
    /* Cada clareira tem uma silhueta de construcao diferente para orientar o jogador. */
    switch(i) {
        case 0: /* acampamento */
            renderer_box(r,sg_v3(x,y+0.16f,z),sg_v3(6.0f,0.32f,4.4f),C(58,46,34));
            renderer_triangle(r,sg_v3(x-4,y+0.15f,z+2),sg_v3(x,y+3.0f,z+2),sg_v3(x+4,y+0.15f,z+2),C(79,68,52));
            renderer_triangle(r,sg_v3(x-4,y+0.15f,z-2),sg_v3(x+4,y+0.15f,z-2),sg_v3(x,y+3.0f,z-2),C(67,58,45));
            renderer_cylinder(r,x+6,y,z,0.42f,0.5f,C(65,48,31),7); break;
        case 1: /* ponte */
            renderer_box(r,sg_v3(x,y+0.38f,z),sg_v3(9.0f,0.38f,3.8f),C(92,68,44));
            for(int k=-3;k<=3;k++) renderer_box(r,sg_v3(x+k*1.25f,y+0.61f,z),sg_v3(1.05f,0.08f,3.6f),C(122,88,52));
            beam(r,sg_v3(x-4,y+1.2f,z-1.5f),sg_v3(x+4,y+1.2f,z-1.5f),0.15f,C(68,52,37));
            beam(r,sg_v3(x-4,y+1.2f,z+1.5f),sg_v3(x+4,y+1.2f,z+1.5f),0.15f,C(68,52,37)); break;
        case 2: /* pedreira */
            for(int k=0;k<11;k++) { float ox=(float)((k*7)%7-3)*1.6f,oz=(float)((k*11)%5-2)*1.5f; renderer_cone(r,x+ox,y,z+oz,1.6f+(k%3)*0.25f,2.0f+(k%4)*0.65f,C(62+k%3*3,65+k%2*4,61),5); }
            renderer_box(r,sg_v3(x,y+1.4f,z-5.0f),sg_v3(4.8f,2.8f,0.5f),C(40,43,41)); break;
        case 3: /* lago e cais */
            renderer_box(r,sg_v3(x,y+0.22f,z-6.0f),sg_v3(3.5f,0.25f,15.0f),C(101,76,49));
            for(int k=-1;k<=1;k+=2) { renderer_cylinder(r,x+k*1.25f,y,z-4.0f,0.15f,1.5f,C(69,52,35),6); }
            break;
        case 4: /* posto florestal */
            renderer_box(r,sg_v3(x,y+1.35f,z),sg_v3(9.0f,2.7f,7.2f),C(83,60,42));
            renderer_box(r,sg_v3(x,y+2.85f,z),sg_v3(10.0f,0.25f,8.0f),C(48,39,32));
            renderer_box(r,sg_v3(x,y+0.92f,z+3.68f),sg_v3(1.6f,1.8f,0.12f),C(27,25,23));
            renderer_box(r,sg_v3(x-2.4f,y+1.6f,z-3.66f),sg_v3(1.5f,0.9f,0.1f),C(28,43,43)); break;
        case 5: /* corte de madeira */
            for(int k=0;k<8;k++) { float zz=z-3.5f+k; renderer_cylinder(r,x-2.0f,y+0.2f,zz,0.48f,5.5f,C(91,64,41),7); }
            renderer_box(r,sg_v3(x+5,y+0.65f,z),sg_v3(3.6f,1.3f,3.2f),C(73,62,45)); break;
        case 6: /* vila */
            for(int k=0;k<4;k++) { float hx=x+(k%2?8.0f:-8.0f),hz=z+(k<2?7.0f:-7.0f); renderer_box(r,sg_v3(hx,y+1.2f,hz),sg_v3(6.0f,2.4f,5.5f),C(75,58,45)); renderer_cone(r,hx,y+2.3f,hz,4.2f,2.0f,C(43,37,32),4); } break;
        case 7: /* cemiterio */
            for(int k=0;k<6;k++) { float gx=x+(k%3-1)*4.0f,gz=z+(k/3-0.5f)*5.0f; renderer_box(r,sg_v3(gx,y+0.7f,gz),sg_v3(1.0f,1.4f,0.26f),C(84,89,82)); renderer_box(r,sg_v3(gx,y+1.25f,gz),sg_v3(0.55f,0.15f,0.28f),C(103,105,96)); } break;
        case 8: /* capela */
            renderer_box(r,sg_v3(x,y+2.0f,z),sg_v3(8.0f,4.0f,10.0f),C(77,67,57));
            renderer_cone(r,x,y+4.0f,z,6.5f,3.0f,C(46,43,39),4);
            renderer_box(r,sg_v3(x,y+2.8f,z+5.1f),sg_v3(1.5f,2.6f,0.15f),C(30,27,25));
            beam(r,sg_v3(x,y+7.0f,z),sg_v3(x,y+9.0f,z),0.18f,C(75,65,53)); break;
        case 9: /* estacao de bombas */
            renderer_box(r,sg_v3(x,y+1.5f,z),sg_v3(9.0f,3.0f,7.0f),C(64,72,67));
            for(int k=-1;k<=1;k++) renderer_cylinder(r,x+k*3.2f,y,z-4.4f,0.8f,4.0f,C(89,96,89),9);
            beam(r,sg_v3(x-5,y+3.4f,z),sg_v3(x+5,y+3.4f,z),0.18f,C(92,99,89)); break;
        case 10: /* galpao de arquivos */
            renderer_box(r,sg_v3(x,y+2.0f,z),sg_v3(12.0f,4.0f,8.0f),C(82,70,54));
            renderer_box(r,sg_v3(x,y+4.2f,z),sg_v3(13.0f,0.25f,9.0f),C(43,40,35));
            for(int k=-1;k<=1;k++) { renderer_box(r,sg_v3(x+k*3.0f,y+1.1f,z+4.1f),sg_v3(2.4f,2.2f,0.15f),C(33,29,25)); }
            break;
        case 11: /* deposito quimico */
            for(int k=-1;k<=1;k++) { renderer_cylinder(r,x+k*3.0f,y,z,1.25f,5.0f,C(106,111,94),10); renderer_cylinder(r,x+k*3.0f,y+4.7f,z,1.36f,0.2f,C(66,77,70),10); }
            renderer_box(r,sg_v3(x,y+0.6f,z+4.0f),sg_v3(10.0f,1.2f,2.0f),C(65,68,57)); break;
        case 12: /* estufa */
            renderer_box(r,sg_v3(x,y+1.7f,z),sg_v3(12.0f,3.4f,8.0f),C(40,63,58));
            renderer_box(r,sg_v3(x,y+3.5f,z),sg_v3(12.8f,0.15f,8.8f),C(84,104,91));
            for(int k=-2;k<=2;k++) { renderer_box(r,sg_v3(x+k*2.1f,y+0.6f,z),sg_v3(0.25f,1.2f,6.8f),C(55,77,66)); }
            break;
        case 13: /* antena */
            beam(r,sg_v3(x,y,z),sg_v3(x,y+22,z),0.35f,C(74,80,76));
            for(int h=4;h<22;h+=4) { beam(r,sg_v3(x-5,y+(float)h,z),sg_v3(x+5,y+(float)h,z),0.12f,C(89,93,84)); beam(r,sg_v3(x-4,y+(float)h,z-3),sg_v3(x+4,y+(float)h,z+3),0.09f,C(81,88,80)); }
            break;
        default: /* mirante opcional */
            renderer_box(r,sg_v3(x,y+0.2f,z),sg_v3(10.0f,0.4f,5.0f),C(76,59,41));
            beam(r,sg_v3(x-5,y+1.4f,z+2),sg_v3(x+5,y+1.4f,z+2),0.12f,C(51,54,49)); break;
    }
}

static void render_photo_evidence(Renderer *r,int i) {
    const StoryArea *a=&story_areas[i];
    float x=a->evidence_x,z=a->evidence_z,y=world_height(x,z);
    if(!renderer_sphere_visible(r,sg_v3(x,y+0.7f,z),2.6f,62.0f))return;
    switch(i) {
        case 0: renderer_box(r,sg_v3(x,y+0.25f,z),sg_v3(1.2f,0.5f,1.0f),C(62,49,36));renderer_box(r,sg_v3(x,y+0.64f,z),sg_v3(0.7f,0.12f,0.8f),C(184,174,148));break;
        case 1: renderer_box(r,sg_v3(x,y+0.23f,z),sg_v3(1.5f,0.4f,0.7f),C(74,58,43));renderer_line3(r,sg_v3(x-0.8f,y+0.55f,z),sg_v3(x+0.8f,y+0.55f,z),0.08f,C(132,111,83));break;
        case 2: renderer_box(r,sg_v3(x,y+0.6f,z),sg_v3(1.0f,1.2f,0.9f),C(51,55,51));renderer_box(r,sg_v3(x,y+1.22f,z),sg_v3(0.7f,0.06f,0.6f),C(190,178,145));break;
        case 3: renderer_box(r,sg_v3(x,y+0.2f,z),sg_v3(1.8f,0.35f,1.0f),C(69,59,46));renderer_box(r,sg_v3(x,y+0.52f,z),sg_v3(0.65f,0.28f,0.38f),C(132,141,126));break;
        case 4: renderer_box(r,sg_v3(x,y+0.45f,z),sg_v3(1.25f,0.9f,0.8f),C(56,53,45));renderer_box(r,sg_v3(x,y+0.94f,z),sg_v3(0.9f,0.07f,0.5f),C(182,173,144));break;
        case 5: renderer_cylinder(r,x,y,z,0.55f,0.7f,C(80,65,46),8);renderer_box(r,sg_v3(x,y+0.78f,z),sg_v3(0.6f,0.1f,0.5f),C(153,143,112));break;
        case 6: renderer_box(r,sg_v3(x,y+0.3f,z),sg_v3(1.5f,0.6f,0.9f),C(65,51,40));renderer_box(r,sg_v3(x,y+0.65f,z),sg_v3(0.25f,0.08f,0.7f),C(159,145,116));break;
        case 7: renderer_box(r,sg_v3(x,y+0.2f,z),sg_v3(1.8f,0.25f,2.4f),C(54,57,53));renderer_box(r,sg_v3(x,y+0.78f,z),sg_v3(0.9f,1.25f,0.2f),C(79,85,76));break;
        case 8: renderer_box(r,sg_v3(x,y+0.32f,z),sg_v3(1.1f,0.6f,0.7f),C(58,48,40));renderer_box(r,sg_v3(x,y+0.7f,z),sg_v3(0.7f,0.1f,0.5f),C(181,169,139));break;
        case 9: renderer_cylinder(r,x,y,z,0.52f,1.15f,C(89,99,89),9);renderer_box(r,sg_v3(x,y+1.2f,z),sg_v3(0.7f,0.1f,0.6f),C(162,169,144));break;
        case 10: renderer_box(r,sg_v3(x,y+0.5f,z),sg_v3(1.5f,1.0f,1.0f),C(70,56,42));renderer_box(r,sg_v3(x,y+1.04f,z),sg_v3(0.8f,0.06f,0.6f),C(177,166,136));break;
        case 11: renderer_box(r,sg_v3(x,y+0.55f,z),sg_v3(1.1f,1.1f,0.9f),C(75,81,65));renderer_box(r,sg_v3(x,y+1.15f,z),sg_v3(0.55f,0.08f,0.5f),C(178,182,147));break;
        case 12: renderer_box(r,sg_v3(x,y+0.25f,z),sg_v3(1.6f,0.5f,1.0f),C(52,69,52));renderer_line3(r,sg_v3(x-0.5f,y+0.55f,z),sg_v3(x+0.5f,y+1.3f,z),0.07f,C(85,114,73));break;
        case 13: renderer_box(r,sg_v3(x,y+0.2f,z),sg_v3(1.0f,0.4f,0.8f),C(44,48,43));renderer_box(r,sg_v3(x,y+0.85f,z),sg_v3(0.68f,0.62f,0.48f),C(92,100,88));break;
        default: renderer_box(r,sg_v3(x,y+0.3f,z),sg_v3(1.2f,0.6f,0.8f),C(79,66,48));break;
    }
}

static void render_story_letter(Renderer *r,const Game *g,int i) {
    if(g->letter_mask & (1ULL << (unsigned int)i)) return;
    const StoryLetter *n=&story_letters[i];
    if(n->day!=g->current_day) return;
    float y=world_height(n->x,n->z);
    if(!renderer_sphere_visible(r,sg_v3(n->x,y+0.55f,n->z),1.4f,42.0f))return;
    renderer_box(r,sg_v3(n->x,y+0.54f,n->z),sg_v3(0.78f,0.08f,0.96f),C(205,195,165));
    renderer_box(r,sg_v3(n->x,y+0.60f,n->z),sg_v3(0.56f,0.018f,0.68f),C(235,228,204));
}

static void render_watch_station(Renderer *r,const Game *g) {
    const float x=70.0f,z=54.0f,y=world_height(x,z);
    if(!renderer_sphere_visible(r,sg_v3(x,y+2.0f,z),15.0f,120.0f))return;
    uint32_t wood=C(76,55,39),trim=C(104,75,49);
    renderer_box(r,sg_v3(x,y+0.12f,z),sg_v3(10.5f,0.22f,8.5f),C(52,43,34));
    /* Piso de tabuas, tapete de uso e detalhes legiveis da sala de vigilancia. */
    for(int k=-4;k<=4;k++)
        renderer_box(r,sg_v3(x+k*1.12f,y+0.245f,z),sg_v3(0.035f,0.018f,8.1f),C(76+(k&1)*5,57+(k&1)*4,41));
    renderer_box(r,sg_v3(x-0.35f,y+0.255f,z+1.45f),sg_v3(5.4f,0.025f,2.35f),C(65,47,35));
    /* Guarita fechada, porta frontal voltada para a estrada sul. */
    renderer_box(r,sg_v3(x-5.0f,y+1.65f,z),sg_v3(0.25f,3.0f,8.2f),wood);
    renderer_box(r,sg_v3(x+5.0f,y+1.65f,z),sg_v3(0.25f,3.0f,8.2f),wood);
    renderer_box(r,sg_v3(x,y+1.65f,z-4.0f),sg_v3(10.0f,3.0f,0.25f),wood);
    renderer_box(r,sg_v3(x-3.25f,y+1.65f,z+4.0f),sg_v3(3.5f,3.0f,0.25f),wood);
    renderer_box(r,sg_v3(x+3.25f,y+1.65f,z+4.0f),sg_v3(3.5f,3.0f,0.25f),wood);
    renderer_box(r,sg_v3(x,y+3.15f,z),sg_v3(10.8f,0.25f,8.8f),C(47,40,33));
    renderer_box(r,sg_v3(x-2.6f,y+1.8f,z-3.86f),sg_v3(2.0f,1.0f,0.08f),C(27,45,47));
    renderer_box(r,sg_v3(x+2.6f,y+1.8f,z-3.86f),sg_v3(2.0f,1.0f,0.08f),C(27,45,47));
    /* Interior: beliche, mesa, radio, mapas e arquivo de turnos. */
    renderer_box(r,sg_v3(x-3.2f,y+0.6f,z-0.9f),sg_v3(2.6f,0.75f,3.0f),C(90,68,49));
    renderer_box(r,sg_v3(x-3.2f,y+1.03f,z-0.9f),sg_v3(2.45f,0.16f,2.85f),C(157,145,120));
    renderer_box(r,sg_v3(x+2.4f,y+0.82f,z-1.6f),sg_v3(3.0f,0.18f,1.5f),C(91,65,43));
    renderer_box(r,sg_v3(x+2.4f,y+1.15f,z-1.6f),sg_v3(0.72f,0.42f,0.48f),C(36,43,40));
    renderer_box(r,sg_v3(x+2.4f,y+1.42f,z-1.6f),sg_v3(0.52f,0.06f,0.34f),C(133,112,76));
    /* Cadeira de madeira, com encosto e quatro pes junto a mesa. */
    renderer_box(r,sg_v3(x+2.4f,y+0.60f,z+0.15f),sg_v3(1.35f,0.16f,1.15f),C(72,48,34));
    renderer_box(r,sg_v3(x+2.4f,y+1.14f,z+0.67f),sg_v3(1.35f,1.05f,0.16f),C(83,56,39));
    for(int sx=-1;sx<=1;sx+=2)for(int sz=-1;sz<=1;sz+=2)
        beam(r,sg_v3(x+2.4f+sx*0.52f,y+0.52f,z+0.15f+sz*0.43f),sg_v3(x+2.4f+sx*0.52f,y+0.08f,z+0.15f+sz*0.43f),0.07f,C(51,37,28));
    /* Luminaria de mesa e brilho quente. */
    renderer_cylinder(r,x+3.25f,y+1.52f,z-1.55f,0.055f,0.38f,C(91,79,58),7);
    renderer_cone(r,x+3.25f,y+1.83f,z-1.55f,0.34f,0.24f,C(167,145,103),7);
    renderer_cylinder(r,x+3.25f,y+1.67f,z-1.55f,0.12f,0.12f,C(211,178,116),7);
    /* Prateleira de registros e caixas identificadas por turno. */
    renderer_box(r,sg_v3(x-4.25f,y+1.32f,z-1.75f),sg_v3(1.05f,2.45f,1.65f),C(57,42,31));
    for(int k=0;k<3;k++) {
        renderer_box(r,sg_v3(x-4.25f,y+0.72f+k*0.70f,z-1.75f),sg_v3(1.0f,0.08f,1.58f),C(110,79,49));
        for(int j=0;j<3;j++)renderer_box(r,sg_v3(x-4.50f+j*0.25f,y+1.05f+k*0.70f,z-1.75f),sg_v3(0.18f,0.48f,0.78f),C(115+j*8,91+j*5,62));
    }
    renderer_box(r,sg_v3(x,y+1.75f,z-3.82f),sg_v3(3.6f,1.3f,0.12f),C(105,82,53));
    for(int k=0;k<4;k++) renderer_box(r,sg_v3(x-1.2f+k*0.8f,y+1.75f,z-3.72f),sg_v3(0.55f,0.72f,0.04f),C(180,168,137));
    /* Torre externa com escada e plataforma elevada. */
    float tx=x+12.0f,tz=z-1.0f;
    for(int sx=-1;sx<=1;sx+=2)for(int sz=-1;sz<=1;sz+=2)
        beam(r,sg_v3(tx+sx*2.4f,y,tz+sz*2.4f),sg_v3(tx+sx*1.55f,y+16.0f,tz+sz*1.55f),0.20f,C(82,59,39));
    renderer_box(r,sg_v3(tx,y+15.7f,tz),sg_v3(5.0f,0.35f,5.0f),trim);
    renderer_box(r,sg_v3(tx,y+18.1f,tz),sg_v3(4.0f,0.18f,3.8f),wood);
    for(int k=0;k<7;k++) renderer_box(r,sg_v3(tx-2.0f+k*0.55f,y+1.1f+k*2.05f,tz+3.0f),sg_v3(1.0f,0.10f,0.55f),C(102,76,50));
    if(!g->tower_door_open) renderer_box(r,sg_v3(x,y+1.35f,z+4.0f),sg_v3(1.55f,2.55f,0.12f),C(39,29,23));
}


static void render_grave(Renderer *r,int i) {
    const GraveSite *grave=&graves[i];
    float x=grave->x,z=grave->z,y=world_height(x,z);
    if(!renderer_sphere_visible(r,sg_v3(x,y+0.7f,z),2.6f,110.0f))return;
    /* A weathered stone slab, headstone and a simple iron cross silhouette. */
    renderer_box(r,sg_v3(x,y+0.13f,z),sg_v3(2.25f,0.22f,3.35f),C(54,59,56));
    renderer_box(r,sg_v3(x,y+0.83f,z-1.05f),sg_v3(1.28f,1.45f,0.30f),C(82,86,79));
    renderer_box(r,sg_v3(x,y+1.38f,z-1.05f),sg_v3(0.84f,0.20f,0.32f),C(91,94,86));
    renderer_box(r,sg_v3(x,y+2.03f,z-1.05f),sg_v3(0.18f,1.22f,0.22f),C(45,49,47));
    renderer_box(r,sg_v3(x,y+2.18f,z-1.05f),sg_v3(0.72f,0.16f,0.24f),C(45,49,47));
    renderer_line3(r,sg_v3(x-0.34f,y+0.36f,z+0.52f),sg_v3(x+0.34f,y+0.36f,z+0.52f),0.035f,C(112,105,91));
}

/* Caixa orientada pelo yaw do carro: lx/lz sao deslocamentos locais (lz = frente). */
static void car_box(Renderer *r,float x,float y,float z,float lx,float ly,float lz,
                    float sx,float sy,float sz,float yaw,uint32_t col) {
    float c=cosf(yaw), s=sinf(yaw);
    Vec3 p[8];
    for(int i=0;i<8;i++) {
        float dx=((i&1)?0.5f:-0.5f)*sx, dy=((i&2)?0.5f:-0.5f)*sy, dz=((i&4)?0.5f:-0.5f)*sz;
        float ux=lx+dx, uz=lz+dz;
        p[i]=sg_v3(x+ux*c+uz*s, y+ly+dy, z-ux*s+uz*c);
    }
    quad(r,p[0],p[1],p[3],p[2],col);
    quad(r,p[4],p[5],p[7],p[6],col);
    quad(r,p[0],p[2],p[6],p[4],col);
    quad(r,p[1],p[3],p[7],p[5],col);
    quad(r,p[0],p[1],p[5],p[4],col);
    quad(r,p[2],p[3],p[7],p[6],col);
}

static void render_parked_car(Renderer *r,const Game *g) {
    float x=g->car_x,z=g->car_z,y=world_height(x,z),yaw=g->car_yaw;
    if(!renderer_sphere_visible(r,sg_v3(x,y+1.1f,z),4.5f,145.0f))return;
    load_world_models();
    if(car_model.loaded) {
        Vec3 origin=sg_v3(x,model_ground_y(&car_model,y,1.0f),z);
        model_draw(r,&car_model,origin,sg_v3(1,1,1),yaw);
        return;
    }
    car_box(r,x,y,z,0,0.72f,0,4.1f,1.0f,6.2f,yaw,C(43,49,48));
    car_box(r,x,y,z,0,1.42f,-0.25f,3.15f,0.95f,2.8f,yaw,C(24,36,39));
    car_box(r,x,y,z,0,1.18f,1.85f,4.2f,0.35f,1.1f,yaw,C(59,61,55));
    car_box(r,x,y,z,-2.0f,0.45f,-1.9f,0.45f,0.8f,0.7f,yaw,C(14,14,14));
    car_box(r,x,y,z,2.0f,0.45f,-1.9f,0.45f,0.8f,0.7f,yaw,C(14,14,14));
    car_box(r,x,y,z,-2.0f,0.45f,1.9f,0.45f,0.8f,0.7f,yaw,C(14,14,14));
    car_box(r,x,y,z,2.0f,0.45f,1.9f,0.45f,0.8f,0.7f,yaw,C(14,14,14));
}

static void render_exit(Renderer *r) {
    float z=158.0f,y=world_height(0,z);
    if(!renderer_sphere_visible(r,sg_v3(0,y+1.5f,z),6.0f,120.0f))return;
    renderer_box(r,sg_v3(0,y+0.25f,z),sg_v3(7.0f,0.5f,3.0f),C(59,49,36));
    beam(r,sg_v3(-4,y+3.3f,z),sg_v3(4,y+3.3f,z),0.25f,C(78,58,40));
    beam(r,sg_v3(-4,y+0.2f,z),sg_v3(-4,y+3.3f,z),0.25f,C(78,58,40));
    beam(r,sg_v3(4,y+0.2f,z),sg_v3(4,y+3.3f,z),0.25f,C(78,58,40));
    renderer_box(r,sg_v3(0,y+2.45f,z-0.1f),sg_v3(5.0f,0.8f,0.2f),C(27,36,31));
}

void world_render(Renderer *r,const Game *g) {
    if(!r||!g)return;
    load_world_models();
    build_trees();
    render_terrain(r);
    render_creek(r);
    render_trails(r);
    render_exit(r);
    for(int i=0;i<STORY_AREA_COUNT;i++) render_site(r,i);
    render_watch_station(r,g);
    render_cabin(r,g);

    /* Frustum + distance cut precede all tree geometry. */
    for(int i=0;i<tree_count;i++) {
        const Tree *t=&trees[i];
        float dx=t->x-r->camera.x, dz=t->z-r->camera.z;
        float d2=dx*dx+dz*dz;
        if(d2>142.0f*142.0f)continue;
        float y=t->ground_y;
        if(!renderer_sphere_visible(r,sg_v3(t->x,y+t->height*0.48f,t->z),t->height*0.62f,142.0f))continue;
        render_tree(r,t,d2);
    }
    render_underbrush(r);
    for(int i=0;i<STORY_AREA_COUNT-1;i++)render_photo_evidence(r,i);
    for(int i=0;i<STORY_LETTER_COUNT;i++) render_story_letter(r,g,i);
    for(int i=0;i<GRAVE_COUNT;i++) render_grave(r,i);
    if(g->scene!=SCENE_DRIVING && g->scene!=SCENE_ARRIVAL)render_parked_car(r,g);
}
