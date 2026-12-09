#include "raylib.h"
#include "raymath.h"
#include <sys/stat.h>

#if defined(__EMSCRIPTEN__)
#include <emscripten/emscripten.h>
#endif

#if defined(_WIN32)
extern "C" int stat64i32(const char* path, struct _stat64i32* buffer) {
    return _stat64i32(path, buffer);
}
#endif

struct Jugador {
    Vector2 posicion;
    float centroX;
    float centroY;
    float velocidad;
    float velocidad_correr;
    float velocidad_lenta;
    float velocidad_dash;
    float escala;
    float velocidadY;
    float sueloY;
    bool enElSuelo;
    Texture2D texturaQuieto;
    Image imagenGif;
    Texture2D texturaGif;
    int totalFrames;
    int frameActual;
    float temporizador;
    float velocidadAnim;
    bool mirandoDerecha;
    float vida;
    float vidaTotal;
    float ataque;
    float dano;
    bool vivo;
    bool escondido;
    bool inmortal;
    bool subiendo;
    bool agarrarMachete;
};

struct Nahual {
    Rectangle rect;
    float centroX;
    float centroY;
    Color color;
    bool activo;
    float vision;
    float ataque;
    float velocidad;
    float velocidad_persigue;
    bool enElSuelo;
    bool subiendo;
    float vidaTotal;
    float vida;
    bool vivo;
    float dano;
};

struct Escondite {
    Rectangle rect;
    float centroX;
    float centroY;
    Color color;
    bool activo;
    float rango;
};

struct Escalera {
    Rectangle rect;
    float centroX;
    Color color;
    bool activo;
    float rango;
};

struct Machete {
    Rectangle rect;
    float centroX;
    float centroY;
    Color color;
    bool activo;
    float rango;
};

struct BotonTactil {
    Rectangle rect;
    const char* texto;
    bool abajo;
    bool antes;
    bool presionado;
};

enum {
    B_IZQ,
    B_DER,
    B_SALTO,
    B_CORRER,
    B_DASH,
    B_ESCONDER,
    B_ESCALERA,
    B_MACHETE,
    B_ATACAR,
    NUM_BOTONES
};

int main() {
    SetConfigFlags(FLAG_WINDOW_RESIZABLE | FLAG_VSYNC_HINT);
    InitWindow(800, 450, "Nahual");
#if !defined(PLATFORM_ANDROID) && !defined(PLATFORM_WEB) && !defined(__ANDROID__) && !defined(__EMSCRIPTEN__)
    MaximizeWindow();
#endif
    SetTargetFPS(60);

    int anchoPantalla = GetScreenWidth();
    int altoPantalla = GetScreenHeight();

    bool modoTactil = false;
#if defined(PLATFORM_ANDROID) || defined(__ANDROID__)
    modoTactil = true;
#elif defined(__EMSCRIPTEN__)
    modoTactil = emscripten_run_script_int("(('ontouchstart' in window) || (navigator.maxTouchPoints > 0)) ? 1 : 0") != 0;
#endif

    BotonTactil botones[NUM_BOTONES] = { 0 };
    botones[B_IZQ].texto = "<";
    botones[B_DER].texto = ">";
    botones[B_SALTO].texto = "SALTAR";
    botones[B_CORRER].texto = "CORRER";
    botones[B_DASH].texto = "DASH";
    botones[B_ESCONDER].texto = "ESCONDER";
    botones[B_ESCALERA].texto = "ESCALERA";
    botones[B_MACHETE].texto = "MACHETE";
    botones[B_ATACAR].texto = "ATACAR";
    bool hayToqueAntes = false;

    const float anchoMapa = 3000.0f;
    const float altoMapa = (float)altoPantalla;
    const float alturaPiso = 600.0f;

    Jugador player;
    player.escala = 1.5f;
    player.velocidad = 300.0f;
    player.velocidad_correr = 450.0f;
    player.velocidad_lenta = 150.0f;
    player.velocidad_dash = 700.0f;
    player.vida = 10.0f;
    player.vidaTotal = 10.0f;
    player.ataque = 170.0f;
    player.dano = 1.0f;
    player.mirandoDerecha = true;
    player.vivo = true;
    player.escondido = false;
    player.inmortal = false;
    player.subiendo = false;
    player.agarrarMachete = false;

    Image imgQuieto = LoadImage("Luis.png");
    int ultimoPixelY = imgQuieto.height - 1;
    bool encontrado = false;

    for (int y = imgQuieto.height - 1; y >= 0 && !encontrado; y--) {
        for (int x = 0; x < imgQuieto.width; x++) {
            if (GetImageColor(imgQuieto, x, y).a > 10) {
                ultimoPixelY = y;
                encontrado = true;
                break;
            }
        }
    }
    int espacioTransparenteAbajo = (imgQuieto.height - 1) - ultimoPixelY;

    player.texturaQuieto = LoadTextureFromImage(imgQuieto);
    UnloadImage(imgQuieto);
    SetTextureFilter(player.texturaQuieto, TEXTURE_FILTER_BILINEAR);

    player.totalFrames = 0;
    player.imagenGif = LoadImageAnim("MovimientoL.gif", &player.totalFrames);
    player.texturaGif = LoadTextureFromImage(player.imagenGif);
    SetTextureFilter(player.texturaGif, TEXTURE_FILTER_BILINEAR);

    player.frameActual = 0;
    player.temporizador = 0.0f;
    player.velocidadAnim = 0.08f;

    player.posicion = (Vector2){
        50.0f,
        (altoPantalla * (2.0f / 3.0f)) - ((player.texturaQuieto.height * player.escala) / 2.0f)
    };
    player.sueloY = player.posicion.y;
    player.velocidadY = 0.0f;
    player.enElSuelo = true;

    float pisoRealY = player.sueloY + ((player.texturaQuieto.height - espacioTransparenteAbajo) * player.escala);
    float piso2RealY = pisoRealY - alturaPiso;

    float sueloPiso1 = player.sueloY;
    float sueloPiso2 = player.sueloY - alturaPiso;

    int pisoActual = 1;
    float sueloActual = sueloPiso1;
    bool subeHaciaArriba = true;

    const float mapaArriba = piso2RealY - 400.0f;

    float velocidadActual = player.velocidad;
    float staminamax = 10.0f;
    float stamina = 10.0f;
    float cooldownDash = 10.0f;
    float tiempoCoolDash = 10.0f;
    bool cansado = false;
    float duracionDash = 2.0f;
    float tiempoDash = 0.0f;
    float tiempoAtaque = 1.0f;
    float tiempoEspera = 0.0f;

    const float fuerzaSalto = -800.0f;
    const float gravedad = 1500.0f;

    Camera2D camera = { 0 };
    camera.target = player.posicion;
    camera.offset = (Vector2){ anchoPantalla / 2.0f, altoPantalla / 2.0f };
    camera.rotation = 0.0f;
    camera.zoom = 1.0f;

    Nahual nahual;
    nahual.rect = (Rectangle){ 2000.0f, pisoRealY - 100.0f, 100.0f, 100.0f };
    nahual.color = BLACK;
    nahual.vision = 400.0f;
    nahual.ataque = 150.0f;
    nahual.activo = true;
    nahual.velocidad = 280.0f;
    nahual.velocidad_persigue = 430.0f;
    nahual.subiendo = false;
    nahual.enElSuelo = true;
    nahual.vivo = true;
    nahual.vidaTotal = 20.0f;
    nahual.vida = 20.0;
    nahual.dano = 1.0f;

    float sueloN1 = pisoRealY - nahual.rect.height;
    float sueloN2 = piso2RealY - nahual.rect.height;

    float tiempoAtaqueN = 1.2f;
    float tiempoEsperaN = 0.0f;
    float velocidadActualN = nahual.velocidad;
    float tempoMov = 0.0f;
    float tiempoCambio = 2.0f;
    int numRandom = 0;
    int pisoActualN = 1;
    bool subeHaciaArribaN = true;

    const int NUM_ESCONDITES = 5;
    Escondite escondites[NUM_ESCONDITES];

    float escondX[NUM_ESCONDITES] = { 1500.0f, 900.0f, 2300.0f, 1100.0f, 2000.0f };
    int   escondPiso[NUM_ESCONDITES] = { 1, 1, 1, 2, 2 };

    for (int i = 0; i < NUM_ESCONDITES; i++) {
        float baseY = (escondPiso[i] == 1) ? pisoRealY : piso2RealY;
        escondites[i].rect = (Rectangle){ escondX[i], baseY - 100.0f, 100.0f, 100.0f };
        escondites[i].color = BROWN;
        escondites[i].rango = 150.0f;
        escondites[i].activo = true;
    }

    Escalera escalera;
    escalera.rect = (Rectangle){ 500.0f, piso2RealY, 300.0f, alturaPiso };
    escalera.color = GRAY;
    escalera.rango = 150.0f;
    escalera.activo = true;

    Machete machete;
    machete.rect = (Rectangle){ 2500.0f, piso2RealY - 20.0f, 20.0f, 20.0f };
    machete.color = LIGHTGRAY;
    machete.rango = 30.0f;
    machete.activo = true;
    
    bool juegoIniciado = false;

    while (!WindowShouldClose()) {
        float deltaTime = GetFrameTime();
        bool seMueve = false;

        anchoPantalla = GetScreenWidth();
        altoPantalla = GetScreenHeight();

        float u = fminf((float)anchoPantalla, (float)altoPantalla) * 0.17f;
        if (u < 70.0f) u = 70.0f;
        float m = u * 0.2f;

        float yAbajo = altoPantalla - u - m;
        float yMedio = yAbajo - u - m;
        float yArriba = yMedio - u - m;
        float xD1 = anchoPantalla - u - m;
        float xD2 = xD1 - u - m;
        float xD3 = xD2 - u - m;

        botones[B_IZQ].rect      = (Rectangle){ m, yAbajo, u, u };
        botones[B_DER].rect      = (Rectangle){ m * 2.0f + u, yAbajo, u, u };

        botones[B_ATACAR].rect   = (Rectangle){ xD1, yAbajo, u, u };
        botones[B_SALTO].rect    = (Rectangle){ xD2, yAbajo, u, u };
        botones[B_DASH].rect     = (Rectangle){ xD3, yAbajo, u, u };

        botones[B_CORRER].rect   = (Rectangle){ xD1, yMedio, u, u };
        botones[B_ESCONDER].rect = (Rectangle){ xD2, yMedio, u, u };
        botones[B_ESCALERA].rect = (Rectangle){ xD3, yMedio, u, u };

        botones[B_MACHETE].rect  = (Rectangle){ xD1, yArriba, u, u };

        Vector2 puntos[10];
        int nPuntos = 0;
        if (modoTactil) {
            int tc = GetTouchPointCount();
            for (int i = 0; i < tc && i < 10; i++) {
                puntos[nPuntos++] = GetTouchPosition(i);
            }
            if (nPuntos == 0 && IsMouseButtonDown(MOUSE_BUTTON_LEFT)) {
                puntos[nPuntos++] = GetMousePosition();
            }
        }

        bool hayToque = (nPuntos > 0);
        bool toqueNuevo = hayToque && !hayToqueAntes;
        hayToqueAntes = hayToque;

        for (int b = 0; b < NUM_BOTONES; b++) {
            botones[b].antes = botones[b].abajo;
            botones[b].abajo = false;
            for (int p = 0; p < nPuntos; p++) {
                if (CheckCollisionPointRec(puntos[p], botones[b].rect)) {
                    botones[b].abajo = true;
                    break;
                }
            }
            botones[b].presionado = botones[b].abajo && !botones[b].antes;
        }

        bool inIzq      = IsKeyDown(KEY_LEFT) || IsKeyDown(KEY_A) || botones[B_IZQ].abajo;
        bool inDer      = IsKeyDown(KEY_RIGHT) || IsKeyDown(KEY_D) || botones[B_DER].abajo;
        bool inCorrer   = IsKeyDown(KEY_LEFT_SHIFT) || IsKeyDown(KEY_RIGHT_SHIFT) || botones[B_CORRER].abajo;
        bool inSalto    = IsKeyPressed(KEY_UP) || IsKeyPressed(KEY_W) || botones[B_SALTO].presionado;
        bool inDash     = IsKeyPressed(KEY_R) || botones[B_DASH].presionado;
        bool inEsconder = IsKeyPressed(KEY_S) || IsKeyPressed(KEY_DOWN) || botones[B_ESCONDER].presionado;
        bool inEscalera = IsKeyPressed(KEY_Q) || botones[B_ESCALERA].presionado;
        bool inMachete  = IsKeyPressed(KEY_E) || botones[B_MACHETE].presionado;
        bool inAtacar   = (!modoTactil && IsMouseButtonPressed(MOUSE_BUTTON_LEFT)) || botones[B_ATACAR].presionado;

        float anchoJugador = player.texturaQuieto.width * player.escala;

        player.centroX = player.posicion.x + (anchoJugador / 2.0f);
        player.centroY = player.posicion.y + ((player.texturaQuieto.height * player.escala) / 2.0f);

        nahual.centroX = nahual.rect.x + (nahual.rect.width / 2.0f);
        nahual.centroY = nahual.rect.y + (nahual.rect.height / 2.0f);

        for (int i = 0; i < NUM_ESCONDITES; i++) {
            escondites[i].centroX = escondites[i].rect.x + (escondites[i].rect.width / 2.0f);
            escondites[i].centroY = escondites[i].rect.y + (escondites[i].rect.height / 2.0f);
        }

        escalera.centroX = escalera.rect.x + (escalera.rect.width / 2.0f);

        machete.centroX = machete.rect.x + (machete.rect.width / 2.0f);
        machete.centroY = machete.rect.y + (machete.rect.height / 2.0f);

        Vector2 centroJugador = { player.centroX, player.centroY };
        Vector2 centroNahual = { nahual.centroX, nahual.centroY };

        float distNahual = Vector2Distance(centroJugador, centroNahual);
        float distEscaleraX = fabsf(player.centroX - escalera.centroX);
        float distEscaleraNX = fabsf(nahual.centroX - escalera.centroX);
        float distMacheteX = fabsf(player.centroX - machete.centroX);

        int indiceEscondite = -1;
        float menorDistEscondite = 1000000.0f;
        for (int i = 0; i < NUM_ESCONDITES; i++) {
            if (!escondites[i].activo) continue;
            Vector2 centroE = { escondites[i].centroX, escondites[i].centroY };
            float d = Vector2Distance(centroJugador, centroE);
            if (d <= escondites[i].rango && d < menorDistEscondite) {
                menorDistEscondite = d;
                indiceEscondite = i;
            }
        }

        bool cercaEscaleraN = distEscaleraNX <= escalera.rango;

        bool viendoJugador = player.vivo && !player.escondido && !player.subiendo && !nahual.subiendo && pisoActual == pisoActualN && distNahual <= nahual.vision;

                if (!juegoIniciado) {
            if (IsKeyPressed(KEY_R) || (modoTactil && toqueNuevo)) {
                juegoIniciado = true;
            }

            BeginDrawing();
                ClearBackground(WHITE);

                const char* textoTitulo = "NAHUAL";
                int tamanoTexto = 50;
                int anchoTexto = MeasureText(textoTitulo, tamanoTexto);

                DrawText(textoTitulo, (anchoPantalla - anchoTexto) / 2, (altoPantalla - tamanoTexto) / 2, tamanoTexto, BLACK);

                const char* textoInicio = modoTactil ? "Toca la pantalla para comenzar" : "Presiona R para comenzar";
                int anchoInicio = MeasureText(textoInicio, 20);
                DrawText(textoInicio, (anchoPantalla - anchoInicio) / 2, (altoPantalla / 2) + 40, 20, BLACK);
            EndDrawing();
        } else {
			if (tempoMov >= tiempoCambio) {
	            tempoMov = 0.0f;
	            numRandom = GetRandomValue(0, 2);
	        }
	
	        if (nahual.subiendo) {
	            nahual.enElSuelo = false;
	
	            if (subeHaciaArribaN) {
	                nahual.rect.y -= nahual.velocidad * deltaTime;
	                if (nahual.rect.y <= sueloN2) {
	                    nahual.rect.y = sueloN2;
	                    nahual.subiendo = false;
	                    pisoActualN = 2;
	                    nahual.enElSuelo = true;
	                    numRandom = GetRandomValue(0, 1);
	                    tempoMov = 0.0f;
	                }
	            } else {
	                nahual.rect.y += nahual.velocidad * deltaTime;
	                if (nahual.rect.y >= sueloN1) {
	                    nahual.rect.y = sueloN1;
	                    nahual.subiendo = false;
	                    pisoActualN = 1;
	                    nahual.enElSuelo = true;
	                    numRandom = GetRandomValue(0, 1);
	                    tempoMov = 0.0f;
	                }
	            }
	        } else if (viendoJugador) {
	            float dx = player.centroX - nahual.centroX;
	            if (fabsf(dx) > 5.0f) {
	                if (dx > 0) nahual.rect.x += nahual.velocidad_persigue * deltaTime;
	                else        nahual.rect.x -= nahual.velocidad_persigue * deltaTime;
	            }
	            nahual.rect.x = Clamp(nahual.rect.x, 0.0f, anchoMapa - nahual.rect.width);
	        } else {
	            if (numRandom == 0) {
	                nahual.rect.x += velocidadActualN * deltaTime;
	                if (nahual.rect.x >= anchoMapa - nahual.rect.width) numRandom = 1;
	            } else if (numRandom == 1) {
	                nahual.rect.x -= velocidadActualN * deltaTime;
	                if (nahual.rect.x <= 0.0f) numRandom = 0;
	            } else if (numRandom == 2 && cercaEscaleraN) {
	                nahual.subiendo = true;
	                subeHaciaArribaN = (pisoActualN == 1);
	                nahual.rect.x = escalera.centroX - (nahual.rect.width / 2.0f);
	            } else if (numRandom == 2) {
	                if (nahual.centroX < escalera.centroX) nahual.rect.x += velocidadActualN * deltaTime;
	                else nahual.rect.x -= velocidadActualN * deltaTime;
	            }
	        }
	
	        nahual.centroX = nahual.rect.x + (nahual.rect.width / 2.0f);
	        nahual.centroY = nahual.rect.y + (nahual.rect.height / 2.0f);
	        centroNahual = (Vector2){ nahual.centroX, nahual.centroY };
	        distNahual = Vector2Distance(centroJugador, centroNahual);
	
	        tempoMov += deltaTime;
	
	        if (player.vivo && nahual.vivo) {
	
	            bool cercaEscondite = (indiceEscondite != -1);
	            bool cercaEscalera = distEscaleraX <= escalera.rango;
	            bool cercaMachete = distMacheteX <= machete.rango;
	
	            if (inMachete && cercaMachete && pisoActual == 2 && !player.agarrarMachete) {
	                player.agarrarMachete = true;
	            }
	
	            if (player.agarrarMachete) {
	                if (player.mirandoDerecha) {
	                    machete.rect.x = player.centroX + machete.rect.width - 12.0f;
	                } else {
	                    machete.rect.x = player.centroX - machete.rect.width - 4.0f;
	                }
	                machete.rect.y = player.centroY + 18.0f;
	            }
	
	            if (inEsconder && !player.subiendo) {
	                if (!player.escondido && player.enElSuelo && cercaEscondite) {
	                    player.escondido = true;
	                    tiempoDash = 0.0f;
	                    player.inmortal = false;
	                } else if (player.escondido) {
	                    player.escondido = false;
	                }
	            }
	
	            if (!player.escondido) {
	                velocidadActual = cansado ? player.velocidad_lenta : player.velocidad;
	
	                if (inEscalera && !player.subiendo && player.enElSuelo && cercaEscalera && escalera.activo) {
	                    player.subiendo = true;
	                    subeHaciaArriba = (pisoActual == 1);
	                    tiempoDash = 0.0f;
	                    player.inmortal = false;
	                    player.velocidadY = 0.0f;
	                    player.enElSuelo = false;
	                    player.posicion.x = escalera.centroX - (anchoJugador / 2.0f);
	                }
	
	                if (player.subiendo) {
	                    if (subeHaciaArriba) {
	                        player.posicion.y -= player.velocidad * deltaTime;
	                        if (player.posicion.y <= sueloPiso2) {
	                            player.posicion.y = sueloPiso2;
	                            player.subiendo = false;
	                            pisoActual = 2;
	                            sueloActual = sueloPiso2;
	                            player.enElSuelo = true;
	                            player.velocidadY = 0.0f;
	                        }
	                    } else {
	                        player.posicion.y += player.velocidad * deltaTime;
	                        if (player.posicion.y >= sueloPiso1) {
	                            player.posicion.y = sueloPiso1;
	                            player.subiendo = false;
	                            pisoActual = 1;
	                            sueloActual = sueloPiso1;
	                            player.enElSuelo = true;
	                            player.velocidadY = 0.0f;
	                        }
	                    }
	                } else {
	                    if (inCorrer && stamina > 0.0f && !cansado && tiempoDash <= 0.0f) {
	                        velocidadActual = player.velocidad_correr;
	                        stamina -= deltaTime;
	                        if (stamina <= 0.0f) {
	                            stamina = 0.0f;
	                            cansado = true;
	                        }
	                    } else if (tiempoDash <= 0.0f) {
	                        if (stamina < staminamax) {
	                            stamina += deltaTime;
	                            if (stamina > staminamax) stamina = staminamax;
	                        }
	                        if (stamina >= 3.0f) {
	                            cansado = false;
	                        }
	                    }
	
	                    if (inDash && stamina >= 4.0f && tiempoDash <= 0.0f && tiempoCoolDash >= cooldownDash) {
	                        tiempoDash = duracionDash;
	                        tiempoCoolDash = 0.0f;
	                        stamina -= 4.0f;
	                    }
	
	                    if (tiempoDash > 0.0f) {
	                        player.inmortal = true;
	                        tiempoDash -= deltaTime;
	                        seMueve = true;
	                        if (player.mirandoDerecha) {
	                            player.posicion.x += player.velocidad_dash * deltaTime;
	                        } else {
	                            player.posicion.x -= player.velocidad_dash * deltaTime;
	                        }
	                    } else {
	                        player.inmortal = false;
	                        if (inDer) {
	                            player.posicion.x += velocidadActual * deltaTime;
	                            player.mirandoDerecha = true;
	                            seMueve = true;
	                        }
	                        if (inIzq) {
	                            player.posicion.x -= velocidadActual * deltaTime;
	                            player.mirandoDerecha = false;
	                            seMueve = true;
	                        }
	                    }
	
	                    player.posicion.x = Clamp(player.posicion.x, 0.0f, anchoMapa - anchoJugador);
	
	                    if (tiempoCoolDash < cooldownDash) {
	                        tiempoCoolDash += deltaTime;
	                        if (tiempoCoolDash > cooldownDash) tiempoCoolDash = cooldownDash;
	                    }
	
	                    if (inSalto && player.enElSuelo) {
	                        player.velocidadY = fuerzaSalto;
	                        player.enElSuelo = false;
	                    }
	
	                    player.velocidadY += gravedad * deltaTime;
	                    player.posicion.y += player.velocidadY * deltaTime;
	
	                    if (player.posicion.y >= sueloActual) {
	                        player.posicion.y = sueloActual;
	                        player.velocidadY = 0.0f;
	                        player.enElSuelo = true;
	                    }
	                }
	
	                player.centroX = player.posicion.x + (anchoJugador / 2.0f);
	                player.centroY = player.posicion.y + ((player.texturaQuieto.height * player.escala) / 2.0f);
	                centroJugador = (Vector2){ player.centroX, player.centroY };
	                distNahual = Vector2Distance(centroJugador, centroNahual);
	
	                if (seMueve && player.enElSuelo && player.totalFrames > 1) {
	                    player.temporizador += deltaTime;
	                    if (player.temporizador >= player.velocidadAnim) {
	                        player.temporizador = 0.0f;
	                        player.frameActual++;
	                        if (player.frameActual >= player.totalFrames) {
	                            player.frameActual = 0;
	                        }
	                        unsigned int offsetBytes = player.imagenGif.width * player.imagenGif.height * 4 * player.frameActual;
	                        UpdateTexture(player.texturaGif, ((unsigned char*)player.imagenGif.data) + offsetBytes);
	                    }
	                } else {
	                    if (player.frameActual != 0) {
	                        player.frameActual = 0;
	                        UpdateTexture(player.texturaGif, player.imagenGif.data);
	                    }
	                    player.temporizador = 0.0f;
	                }
	            }
	
	            if (tiempoEspera < tiempoAtaque) {
	                tiempoEspera += deltaTime;
	            }
	
	            if (inAtacar && !player.escondido && pisoActual == pisoActualN && distNahual <= player.ataque && tiempoEspera >= tiempoAtaque && player.agarrarMachete) {
	                nahual.vida -= player.dano;
	                tiempoEsperaN = 0.0f;
	                tiempoEspera = 0.0f;
	            }
	
	            if (nahual.vida <= 0.0f) {
	                nahual.vivo = false;
	            }
	
	            if (tiempoEsperaN < tiempoAtaqueN) {
	                tiempoEsperaN += deltaTime;
	            }
	
	            if (!player.escondido && !player.inmortal && pisoActual == pisoActualN && distNahual <= nahual.ataque && tiempoEsperaN >= tiempoAtaqueN) {
	                player.vida -= nahual.dano;
	                tiempoEsperaN = 0.0f;
	            }
	
	            if (player.vida <= 0.0f) {
	                player.vivo = false;
	            }
	
	            Texture2D texturaActual = (seMueve && player.enElSuelo) ? player.texturaGif : player.texturaQuieto;
	            float anchoTex = (float)texturaActual.width;
	            float altoTex = (float)texturaActual.height;
	
	            Rectangle sourceRec = {
	                0.0f,
	                0.0f,
	                player.mirandoDerecha ? anchoTex : -anchoTex,
	                altoTex
	            };
	
	            Rectangle destRec = {
	                (float)((int)(player.posicion.x + 0.5f)),
	                (float)((int)(player.posicion.y + 0.5f)),
	                anchoTex * player.escala,
	                altoTex * player.escala
	            };
	
	            camera.offset = (Vector2){ anchoPantalla / 2.0f, altoPantalla / 2.0f };
	            camera.target.x = player.posicion.x + (destRec.width / 2.0f);
	            camera.target.y = player.posicion.y + (destRec.height / 2.0f);
	
	            float mitadPantallaX = (anchoPantalla / 2.0f) / camera.zoom;
	            float mitadPantallaY = (altoPantalla / 2.0f) / camera.zoom;
	
	            float maxCamX = (anchoMapa > anchoPantalla) ? (anchoMapa - mitadPantallaX) : mitadPantallaX;
	            float minCamY = mapaArriba + mitadPantallaY;
	            float maxCamY = altoMapa - mitadPantallaY;
	            if (minCamY > maxCamY) minCamY = maxCamY;
	
	            camera.target.x = Clamp(camera.target.x, mitadPantallaX, maxCamX);
	            camera.target.y = Clamp(camera.target.y, minCamY, maxCamY);
	
	            BeginDrawing();
	                ClearBackground(RAYWHITE);
	
	                BeginMode2D(camera);
	                    DrawLine(0, (int)pisoRealY, (int)anchoMapa, (int)pisoRealY, LIGHTGRAY);
	                    DrawRectangle(0, (int)piso2RealY, (int)anchoMapa, 20, DARKGRAY);
	
	                    if (escalera.activo) {
	                        DrawRectangleRec(escalera.rect, escalera.color);
	                        for (float yy = escalera.rect.y + 20.0f; yy < escalera.rect.y + escalera.rect.height; yy += 30.0f) {
	                            DrawLine((int)escalera.rect.x, (int)yy, (int)(escalera.rect.x + escalera.rect.width), (int)yy, DARKGRAY);
	                        }
	                        if (cercaEscalera && !player.subiendo && player.enElSuelo) {
	                            DrawText(modoTactil ? "ESCALERA" : "Q", (int)escalera.centroX - (modoTactil ? 50 : 8), (int)((pisoActual == 1 ? pisoRealY : piso2RealY) - 160), 30, RED);
	                        }
	                    }
	
	                    if (nahual.activo) {
	                        DrawRectangleRec(nahual.rect, nahual.color);
	
	                        DrawRectangle((int)nahual.centroX - 40, (int)nahual.centroY - 70, 80, 16, LIGHTGRAY);
	                        DrawRectangle((int)nahual.centroX - 40, (int)nahual.centroY - 70, (int)(80 * (nahual.vida / nahual.vidaTotal)), 16, RED);
	                        DrawRectangleLines((int)nahual.centroX - 40, (int)nahual.centroY - 70, 80, 16, DARKGRAY);
	
	                        DrawCircleLines((int)nahual.centroX, (int)nahual.centroY, nahual.vision, Fade(RED, 0.4f));
	                        DrawCircleLines((int)nahual.centroX, (int)nahual.centroY, nahual.ataque, Fade(RED, 0.4f));
	
	                        if (viendoJugador) {
	                            DrawText("!", (int)nahual.centroX - 5, (int)nahual.rect.y - 35, 30, RED);
	                        }
	                    }
	
	                    for (int i = 0; i < NUM_ESCONDITES; i++) {
	                        if (!escondites[i].activo) continue;
	
	                        DrawRectangleRec(escondites[i].rect, escondites[i].color);
	
	                        DrawCircleLines((int)escondites[i].centroX, (int)escondites[i].centroY, escondites[i].rango, Fade(RED, 0.4f));
	
	                        if (i == indiceEscondite) {
	                            DrawText(modoTactil ? "ESCONDER" : "S", (int)escondites[i].centroX - (modoTactil ? 50 : 5), (int)escondites[i].rect.y - 35, 30, RED);
	                        }
	                    }
	
	                    if (!player.escondido) {
	                        DrawTexturePro(texturaActual, sourceRec, destRec, (Vector2){0, 0}, 0.0f, WHITE);
	                    }
	
	                    if (machete.activo && !(player.agarrarMachete && player.escondido)) {
	                        DrawRectangleRec(machete.rect, machete.color);
	
	                        if (cercaMachete && pisoActual == 2 && !player.agarrarMachete) {
	                            DrawText(modoTactil ? "MACHETE" : "E", (int)machete.centroX - (modoTactil ? 40 : 5), (int)machete.rect.y - 35, 30, RED);
	                        }
	                    }
	                EndMode2D();
	
	                if (!modoTactil) {
	                    DrawText("A/D o Flechas: Mover | Shift: Correr | R: Dash | W/Arriba: Saltar | S/Abajo: Esconderse | Q: Escalera | E: Machete | ESC: Cerrar", 15, 15, 20, DARKGRAY);
	                }
	
	                DrawRectangle(15, 45, 250, 20, LIGHTGRAY);
	                DrawRectangle(15, 45, (int)(250 * (stamina / staminamax)), 20, cansado ? RED : GREEN);
	                DrawRectangleLines(15, 45, 250, 20, DARKGRAY);
	
	                DrawRectangle(15, 75, 250, 20, LIGHTGRAY);
	                DrawRectangle(15, 75, (int)(250 * (tiempoCoolDash / cooldownDash)), 20, (tiempoCoolDash >= cooldownDash) ? BLUE : SKYBLUE);
	                DrawRectangleLines(15, 75, 250, 20, DARKGRAY);
	
	                DrawRectangle(15, 105, 250, 20, LIGHTGRAY);
	                DrawRectangle(15, 105, (int)(250 * (player.vida / player.vidaTotal)), 20, RED);
	                DrawRectangleLines(15, 105, 250, 20, DARKGRAY);
	
	                if (modoTactil) {
	                    for (int b = 0; b < NUM_BOTONES; b++) {
	                        Color relleno = botones[b].abajo ? Fade(BLACK, 0.65f) : Fade(DARKGRAY, 0.40f);
	                        DrawRectangleRounded(botones[b].rect, 0.3f, 8, relleno);
	                        DrawRectangleRoundedLines(botones[b].rect, 0.3f, 8, Fade(BLACK, 0.7f));
	
	                        int tam = (int)(u * 0.30f);
	                        if (tam < 10) tam = 10;
	                        while (tam > 10 && MeasureText(botones[b].texto, tam) > (int)(u * 0.9f)) tam--;
	
	                        int anchoT = MeasureText(botones[b].texto, tam);
	                        DrawText(botones[b].texto,
	                                 (int)(botones[b].rect.x + (u - anchoT) / 2.0f),
	                                 (int)(botones[b].rect.y + (u - tam) / 2.0f),
	                                 tam, WHITE);
	                    }
	                }
	
	            EndDrawing();
	        } else if (nahual.vivo) {
	            nahual.rect = (Rectangle){ 2000.0f, sueloN1, 100.0f, 100.0f };
	            nahual.subiendo = false;
	            nahual.enElSuelo = true;
	            pisoActualN = 1;
	            numRandom = 0;
	            tempoMov = 0.0f;
	
	            player.agarrarMachete = false;
	            machete.rect.x = 2500.0f;
	            machete.rect.y = piso2RealY - 20.0f;
	
	            player.vida = player.vidaTotal;
	
	            if (IsKeyPressed(KEY_R) || (modoTactil && toqueNuevo)) {
	                player.vivo = true;
	                player.escondido = false;
	                player.inmortal = false;
	                player.subiendo = false;
	
	                pisoActual = 1;
	                sueloActual = sueloPiso1;
	
	                player.posicion.x = 50.0f;
	                player.posicion.y = sueloPiso1;
	                player.velocidadY = 0.0f;
	                player.enElSuelo = true;
	                stamina = staminamax;
	                cansado = false;
	                tiempoDash = 0.0f;
	                tiempoCoolDash = cooldownDash;
	            }
	
	            BeginDrawing();
	                ClearBackground(WHITE);
	
	                const char* textoMuerte = "Moriste";
	                int tamanoTexto = 50;
	                int anchoTexto = MeasureText(textoMuerte, tamanoTexto);
	
	                DrawText(textoMuerte, (anchoPantalla - anchoTexto) / 2, (altoPantalla - tamanoTexto) / 2, tamanoTexto, RED);
	
	                const char* textoReinicio = modoTactil ? "Toca la pantalla para reintentar" : "Presiona R para reintentar";
	                int anchoReinicio = MeasureText(textoReinicio, 20);
	                DrawText(textoReinicio, (anchoPantalla - anchoReinicio) / 2, (altoPantalla / 2) + 40, 20, RED);
	            EndDrawing();
	        } else {
	            BeginDrawing();
	                ClearBackground(WHITE);
	
	                const char* textoGanaste = "Ganaste";
	                int tamanoTextoG = 50;
	                int anchoTextoG = MeasureText(textoGanaste, tamanoTextoG);
	
	                DrawText(textoGanaste, (anchoPantalla - anchoTextoG) / 2, (altoPantalla - tamanoTextoG) / 2, tamanoTextoG, GREEN);
	
	                if (!modoTactil) {
	                    const char* textoCerrar = "Presiona Esc para cerrar";
	                    int anchoCerrar = MeasureText(textoCerrar, 20);
	                    DrawText(textoCerrar, (anchoPantalla - anchoCerrar) / 2, (altoPantalla / 2) + 40, 20, GREEN);
	                }
	            EndDrawing();
	        }
    	}
    }

    UnloadTexture(player.texturaQuieto);
    UnloadTexture(player.texturaGif);
    UnloadImage(player.imagenGif);
    CloseWindow();

    return 0;
}
