#ifndef GUI_H
#define GUI_H
#include <SFML/Graphics.hpp>
#include <sstream>
#include <map>
#include <cmath>
#include <algorithm>
#include <vector>
#include <string>
#include "funciones.h"
using namespace sf;
using namespace std;

struct NodoVista {
    Nodo* nodo;
    Vector2f pos, destino;
    float radio = 26.0f;
    float alpha = 255.0f;
    bool eliminando = false;
    bool resaltado = false;
    bool desbalanceado = false;
};

vector<NodoVista> nodosVista;
map<Nodo*, Vector2f> posiciones;
Font fuente;
float velocidadAnim = 1.0f;

const float WIN_W = 1120.0f;
const float WIN_H = 720.0f;
const float ARBOL_X = WIN_W * 0.5f;
const float ARBOL_Y = 365.0f;

struct Animacion {
    string tipo;
    int valor;
    int valor2;
    string detalle;
    float tiempo = 0.0f;
    float duracion = 0.85f;
    bool activa = false;
};
Animacion animActual;

void calcularPosiciones(Nodo* r, int nivel, float x, float ancho, float yBase, float dy) {
    if (!r) return;
    posiciones[r] = Vector2f(x, yBase + nivel * dy);
    calcularPosiciones(r->izquierdo, nivel + 1, x - ancho, ancho * 0.55f, yBase, dy);
    calcularPosiciones(r->derecho, nivel + 1, x + ancho, ancho * 0.55f, yBase, dy);
}

void reconstruirVista(Nodo* raiz) {
    posiciones.clear();
    float yBase = 175.0f;
    float dy = 102.0f;
    calcularPosiciones(raiz, 0, ARBOL_X, 210.0f, yBase, dy);

    map<Nodo*, bool> existentes;
    for (auto &nv : nodosVista) existentes[nv.nodo] = true;

    for (auto &p : posiciones) {
        if (!existentes.count(p.first)) {
            NodoVista nv;
            nv.nodo = p.first;
            nv.pos = Vector2f(ARBOL_X, yBase);
            nv.destino = p.second;
            nodosVista.push_back(nv);
        }
    }
    for (size_t i = 0; i < nodosVista.size();) {
        auto it = posiciones.find(nodosVista[i].nodo);
        if (it == posiciones.end()) nodosVista.erase(nodosVista.begin() + i);
        else { nodosVista[i].destino = it->second; i++; }
    }
}

void siguienteAccion(string &msgEstado) {
    if (acciones.empty()) { animActual.activa = false; return; }
    Accion a = acciones.front();
    acciones.erase(acciones.begin());
    animActual.tipo = a.tipo;
    animActual.valor = a.valor;
    animActual.valor2 = a.valor2;
    animActual.detalle = a.detalle;
    animActual.tiempo = 0.0f;
    animActual.activa = true;

    if (!a.detalle.empty()) msgEstado = a.detalle;

    for (auto &nv : nodosVista) {
        nv.resaltado = false;
        nv.desbalanceado = false;
    }

    if (a.tipo == "ELIMINAR") {
        for (auto &nv : nodosVista)
            if (nv.nodo->dato == a.valor) nv.eliminando = true;
    }

    if (a.tipo == "ROTACION_DER" || a.tipo == "ROTACION_IZQ" || a.tipo == "DOBLE_ID" || a.tipo == "DOBLE_DI") {
        for (auto &nv : nodosVista) {
            bool match = (nv.nodo->dato == a.valor || nv.nodo->dato == a.valor2 ||
                          (nv.nodo->izquierdo && (nv.nodo->izquierdo->dato == a.valor || nv.nodo->izquierdo->dato == a.valor2)) ||
                          (nv.nodo->derecho && (nv.nodo->derecho->dato == a.valor || nv.nodo->derecho->dato == a.valor2)));
            nv.resaltado = match;
            nv.desbalanceado = match;
        }
    }
}

void animar(float dt, Nodo* raiz, string &msgEstado) {
    float vel = velocidadAnim;
    float suavizado = std::min(1.0f, 8.0f * vel * dt);

    for (auto &nv : nodosVista) {
        nv.pos += (nv.destino - nv.pos) * suavizado;
        if (nv.eliminando) nv.alpha -= 340.0f * vel * dt;
    }

    if (animActual.activa) {
        animActual.tiempo += dt * vel;
        float t = animActual.tiempo / animActual.duracion;
        if (t >= 1.0f) {
            animActual.activa = false;
            for (auto &nv : nodosVista) {
                nv.resaltado = false;
                nv.desbalanceado = false;
                nv.radio = 26.0f;
            }
        } else {
            float onda = sin(t * 3.14159f);
            for (auto &nv : nodosVista) {
                if (nv.resaltado) {
                    nv.radio = 26.0f * (1.0f + 0.16f * onda);
                    float dir = (animActual.tipo == "ROTACION_DER" || animActual.tipo == "DOBLE_ID") ? -1.0f : 1.0f;
                    nv.pos.x += dir * 14.0f * onda;
                    nv.pos.y -= 6.0f * onda;
                } else {
                    nv.radio = 26.0f;
                }
            }
        }
    } else {
        for (auto &nv : nodosVista) nv.radio = 26.0f;
    }

    bool huboEliminacion = false;
    for (size_t i = 0; i < nodosVista.size();) {
        if (nodosVista[i].eliminando && nodosVista[i].alpha <= 0.0f) {
            nodosVista.erase(nodosVista.begin() + i);
            huboEliminacion = true;
        } else i++;
    }
    if (huboEliminacion) reconstruirVista(raiz);
    if (!animActual.activa && !acciones.empty()) siguienteAccion(msgEstado);
}

void dibujarFlecha(RenderWindow &win, Vector2f a, Vector2f b, Color color) {
    Vector2f dir = b - a;
    float len = sqrt(dir.x * dir.x + dir.y * dir.y);
    if (len < 1.0f) return;
    dir /= len;
    Vector2f inicio = a + dir * 28.0f;
    Vector2f fin = b - dir * 28.0f;

    Vertex linea[] = { Vertex(inicio, color), Vertex(fin, color) };
    win.draw(linea, 2, Lines);

    Vector2f perp(-dir.y, dir.x);
    Vector2f p1 = fin - dir * 10.0f + perp * 5.5f;
    Vector2f p2 = fin - dir * 10.0f - perp * 5.5f;
    Vertex punta[] = {
        Vertex(fin, color), Vertex(p1, color),
        Vertex(p1, color), Vertex(p2, color),
        Vertex(p2, color), Vertex(fin, color)
    };
    win.draw(punta, 6, Lines);
}

void dibujarArbol(RenderWindow &win, int resaltar) {
    if (nodosVista.empty()) {
        Text vacio;
        vacio.setFont(fuente);
        vacio.setString("Arbol vacio - ingrese una clave (0 a 99) en Insertar para comenzar");
        vacio.setCharacterSize(19);
        vacio.setFillColor(Color(85, 115, 95));
        FloatRect r = vacio.getLocalBounds();
        vacio.setOrigin(r.left + r.width / 2.0f, r.top + r.height / 2.0f);
        vacio.setPosition(ARBOL_X, ARBOL_Y);
        win.draw(vacio);
        return;
    }

    for (auto &nv : nodosVista) {
        if (nv.nodo->izquierdo)
            for (auto &h : nodosVista)
                if (h.nodo == nv.nodo->izquierdo)
                    dibujarFlecha(win, nv.pos, h.pos, Color(65, 115, 80));
        if (nv.nodo->derecho)
            for (auto &h : nodosVista)
                if (h.nodo == nv.nodo->derecho)
                    dibujarFlecha(win, nv.pos, h.pos, Color(65, 115, 80));
    }

    for (auto &nv : nodosVista) {
        CircleShape sombra(nv.radio);
        sombra.setOrigin(nv.radio, nv.radio);
        sombra.setPosition(nv.pos + Vector2f(3.0f, 4.0f));
        sombra.setFillColor(Color(0, 0, 0, 35));
        win.draw(sombra);

        CircleShape c(nv.radio);
        c.setOrigin(nv.radio, nv.radio);
        c.setPosition(nv.pos);

        Color relleno(205, 238, 214);
        if (nv.desbalanceado) relleno = Color(255, 185, 155);
        else if (nv.resaltado) relleno = Color(255, 235, 150);
        else if (nv.nodo->dato == resaltar) relleno = Color(255, 240, 120);

        relleno.a = (Uint8)std::max(0, (int)nv.alpha);
        c.setFillColor(relleno);
        c.setOutlineThickness(3.0f);
        c.setOutlineColor(nv.desbalanceado ? Color(175, 65, 45) : Color(45, 95, 60));
        win.draw(c);

        Text t;
        t.setFont(fuente);
        t.setString(to_string(nv.nodo->dato));
        t.setCharacterSize(16);
        t.setStyle(Text::Bold);
        t.setFillColor(Color(25, 50, 32));
        FloatRect tr = t.getLocalBounds();
        t.setOrigin(tr.left + tr.width / 2.0f, tr.top + tr.height / 2.0f);
        t.setPosition(nv.pos);
        win.draw(t);

        string fe = "h:" + to_string(altura(nv.nodo)) + " FE:" + to_string(factorEquilibrio(nv.nodo));
        Text tf;
        tf.setFont(fuente);
        tf.setString(fe);
        tf.setCharacterSize(11);
        tf.setFillColor(Color(55, 88, 66));
        FloatRect tfr = tf.getLocalBounds();
        tf.setOrigin(tfr.left + tfr.width / 2.0f, 0.0f);
        tf.setPosition(nv.pos.x, nv.pos.y + nv.radio + 3.0f);
        win.draw(tf);
    }
}

void dibujarBoton(RenderWindow &win, RectangleShape &b, const string &texto, bool activo = false, bool peligro = false) {
    if (activo) b.setFillColor(Color(175, 218, 186));
    else if (peligro) b.setFillColor(Color(230, 195, 185));
    else b.setFillColor(Color(242, 250, 245));
    b.setOutlineThickness(activo ? 2.0f : 1.5f);
    b.setOutlineColor(peligro ? Color(155, 85, 70) : (activo ? Color(35, 110, 65) : Color(65, 125, 85)));
    win.draw(b);

    Text t;
    t.setFont(fuente);
    t.setString(texto);
    t.setCharacterSize(12);
    t.setFillColor(Color(25, 58, 38));
    FloatRect tr = t.getLocalBounds();
    t.setOrigin(tr.left + tr.width / 2.0f, tr.top + tr.height / 2.0f);
    t.setPosition(b.getPosition().x + b.getSize().x / 2.0f, b.getPosition().y + b.getSize().y / 2.0f);
    win.draw(t);
}

void dibujarInput(RenderWindow &win, RectangleShape &box, const string &placeholder, const string &valor, bool enfocado) {
    box.setFillColor(enfocado ? Color(255, 255, 255) : Color(246, 252, 248));
    box.setOutlineThickness(enfocado ? 2.0f : 1.2f);
    box.setOutlineColor(enfocado ? Color(35, 110, 65) : Color(120, 165, 135));
    win.draw(box);

    Text t;
    t.setFont(fuente);
    string texto = valor.empty() ? placeholder : (valor + (enfocado ? "_" : ""));
    t.setString(texto);
    t.setCharacterSize(12);
    t.setFillColor(valor.empty() ? Color(115, 140, 122) : Color(20, 50, 30));
    FloatRect tr = t.getLocalBounds();
    t.setOrigin(0.0f, tr.top + tr.height / 2.0f);
    t.setPosition(box.getPosition().x + 8.0f, box.getPosition().y + box.getSize().y / 2.0f);
    win.draw(t);
}

int ejecutarGUI() {
    RenderWindow win(VideoMode((unsigned)WIN_W, (unsigned)WIN_H), "Arbol AVL - GUI");
    win.setFramerateLimit(60);
    if (!fuente.loadFromFile("C:/Windows/Fonts/arial.ttf")) return 1;

    View vistaFija(FloatRect(0.0f, 0.0f, WIN_W, WIN_H));
    win.setView(vistaFija);

    Nodo* raiz = NULL;
    string msg = "Listo. Solo se admiten numeros positivos del 0 al 99.";

    string valInput[3] = { "", "", "" };
    int inputActivo = 0;
    int menuDesplegado = 0;
    int subResaltado = -1;
    float timerSubRes = 0.0f;
    bool alturaResaltada = false;
    float timerAlturaRes = 0.0f;

    vector<int> camino;
    float timerRes = 0.0f;
    Clock clock;

    RectangleShape barraSup(Vector2f(WIN_W, 92.0f));
    barraSup.setPosition(0.0f, 0.0f);
    barraSup.setFillColor(Color(208, 236, 217));
    barraSup.setOutlineThickness(1.0f);
    barraSup.setOutlineColor(Color(150, 190, 160));

    RectangleShape barraInf(Vector2f(WIN_W, 44.0f));
    barraInf.setPosition(0.0f, WIN_H - 44.0f);
    barraInf.setFillColor(Color(52, 102, 72));

    RectangleShape inpInsertar(Vector2f(78.0f, 28.0f));
    inpInsertar.setPosition(16.0f, 14.0f);
    RectangleShape btnInsertar(Vector2f(76.0f, 28.0f));
    btnInsertar.setPosition(98.0f, 14.0f);

    RectangleShape inpBuscar(Vector2f(78.0f, 28.0f));
    inpBuscar.setPosition(194.0f, 14.0f);
    RectangleShape btnBuscarMenu(Vector2f(92.0f, 28.0f));
    btnBuscarMenu.setPosition(276.0f, 14.0f);

    RectangleShape inpBorrar(Vector2f(78.0f, 28.0f));
    inpBorrar.setPosition(388.0f, 14.0f);
    RectangleShape btnBorrarMenu(Vector2f(92.0f, 28.0f));
    btnBorrarMenu.setPosition(470.0f, 14.0f);

    RectangleShape btnRecorridosMenu(Vector2f(112.0f, 28.0f));
    btnRecorridosMenu.setPosition(582.0f, 14.0f);

    RectangleShape btnAlturaFE(Vector2f(104.0f, 28.0f));
    btnAlturaFE.setPosition(704.0f, 14.0f);

    RectangleShape btnVelMenos(Vector2f(28.0f, 28.0f));
    btnVelMenos.setPosition(865.0f, 14.0f);
    RectangleShape barraVel(Vector2f(130.0f, 6.0f));
    barraVel.setPosition(900.0f, 25.0f);
    barraVel.setFillColor(Color(145, 185, 158));
    RectangleShape zonaSlider(Vector2f(136.0f, 24.0f));
    zonaSlider.setPosition(897.0f, 16.0f);
    CircleShape perillaVel(8.0f);
    perillaVel.setFillColor(Color(45, 105, 70));
    float sliderPos = 0.35f;
    velocidadAnim = 0.25f + sliderPos * 2.5f;
    bool arrastrandoVel = false;
    RectangleShape btnVelMas(Vector2f(28.0f, 28.0f));
    btnVelMas.setPosition(1037.0f, 14.0f);

    vector<RectangleShape> subBotones;
    vector<string> subEtiquetas;
    vector<int> subAcciones;

    auto abrirSubmenu = [&](int tipo) {
        menuDesplegado = (menuDesplegado == tipo) ? 0 : tipo;
        subBotones.clear();
        subEtiquetas.clear();
        subAcciones.clear();
        subResaltado = -1;
        if (menuDesplegado == 0) return;

        float xBase = 194.0f;
        if (menuDesplegado == 1) {
            xBase = 194.0f;
            subEtiquetas = { "ABB (BST)", "Anchura (BFS)", "Profundidad (DFS)" };
            subAcciones = { 101, 102, 103 };
        } else if (menuDesplegado == 2) {
            xBase = 388.0f;
            subEtiquetas = { "Mayor menores", "Menor mayores" };
            subAcciones = { 201, 202 };
        } else if (menuDesplegado == 3) {
            xBase = 582.0f;
            subEtiquetas = { "Pre-Orden", "In-Orden", "Post-Orden" };
            subAcciones = { 301, 302, 303 };
        }

        float xCur = xBase;
        for (size_t i = 0; i < subEtiquetas.size(); i++) {
            float w = (subEtiquetas[i].size() > 11) ? 114.0f : 92.0f;
            RectangleShape b(Vector2f(w, 26.0f));
            b.setPosition(xCur, 53.0f);
            subBotones.push_back(b);
            xCur += w + 6.0f;
        }
    };

    auto validarRango0a99 = [&](const string &s, int &out) -> bool {
        if (s.empty()) return false;
        out = atoi(s.c_str());
        return (out >= 0 && out <= 99);
    };

    auto obtenerNivel = [&](Nodo* r, int objetivo) -> int {
        int nivel = 0;
        while (r) {
            if (r->dato == objetivo) return nivel;
            r = (objetivo < r->dato) ? r->izquierdo : r->derecho;
            nivel++;
        }
        return -1;
    };

    auto ejecutarInsertar = [&]() {
        if (valInput[0].empty()) { msg = "Ingrese una clave (0 a 99) en Insertar"; return; }
        int v = 0;
        if (!validarRango0a99(valInput[0], v)) {
            msg = "Error: solo se admiten numeros positivos del 0 al 99.";
            valInput[0].clear();
            return;
        }
        raiz = insertar(raiz, v, msg);
        reconstruirVista(raiz);
        valInput[0].clear();
    };

    auto ejecutarBuscar = [&](int tipoBusq) {
        if (valInput[1].empty()) { msg = "Ingrese una clave (0 a 99) en Buscar"; return; }
        int v = 0;
        if (!validarRango0a99(valInput[1], v)) {
            msg = "Error: solo se admiten numeros positivos del 0 al 99.";
            valInput[1].clear();
            return;
        }
        if (tipoBusq == 1) camino = buscarBST(raiz, v);
        else if (tipoBusq == 2) camino = buscarAnchura(raiz, v);
        else camino = buscarProfundidad(raiz, v);
        timerRes = 0.0f;
        string nom = (tipoBusq == 1) ? "ABB (BST)" : (tipoBusq == 2 ? "BFS" : "DFS");

        bool encontrado = !camino.empty() && camino.back() == v;
        if (!encontrado) {
            msg = "Clave " + to_string(v) + " no encontrada (" + nom + ")";
        } else {
            string ruta = "";
            for (size_t i = 0; i < camino.size(); i++) {
                ruta += to_string(camino[i]);
                if (i + 1 < camino.size()) ruta += " -> ";
            }
            int niv = obtenerNivel(raiz, v);
            msg = "Encontrado " + to_string(v) + " (" + nom + ") | Nivel: " + to_string(niv) + " | Ruta: " + ruta;
        }
        valInput[1].clear();
    };

    auto ejecutarBorrar = [&](int metodo) {
        if (valInput[2].empty()) { msg = "Ingrese una clave (0 a 99) en Borrar"; return; }
        int v = 0;
        if (!validarRango0a99(valInput[2], v)) {
            msg = "Error: solo se admiten numeros positivos del 0 al 99.";
            valInput[2].clear();
            return;
        }
        raiz = eliminar(raiz, v, metodo, msg);
        reconstruirVista(raiz);
        valInput[2].clear();
    };

    auto ejecutarRecorrido = [&](int tipoRec) {
        vector<int> o;
        string nom = "";
        if (tipoRec == 1) { preorden(raiz, o); nom = "Pre-Orden: "; }
        else if (tipoRec == 2) { inorden(raiz, o); nom = "In-Orden: "; }
        else { postorden(raiz, o); nom = "Post-Orden: "; }
        msg = nom;
        for (int x : o) msg += to_string(x) + " ";
        camino = o;
        timerRes = 0.0f;
    };

    auto actualizarVel = [&](float nuevoPos) {
        sliderPos = std::max(0.0f, std::min(1.0f, nuevoPos));
        velocidadAnim = 0.25f + sliderPos * 2.5f;
    };

    while (win.isOpen()) {
        Event ev;
        while (win.pollEvent(ev)) {
            if (ev.type == Event::Closed) win.close();

            if (ev.type == Event::Resized) {
                win.setView(vistaFija);
            }

            if (ev.type == Event::MouseButtonReleased && ev.mouseButton.button == Mouse::Left) {
                arrastrandoVel = false;
            }

            if (ev.type == Event::MouseMoved && arrastrandoVel) {
                Vector2f m = win.mapPixelToCoords(Vector2i(ev.mouseMove.x, ev.mouseMove.y), vistaFija);
                float p = (m.x - 900.0f) / 130.0f;
                actualizarVel(p);
            }

            if (ev.type == Event::TextEntered) {
                if (ev.text.unicode == 8 && !valInput[inputActivo].empty()) {
                    valInput[inputActivo].pop_back();
                } else if (ev.text.unicode == 13) {
                    if (inputActivo == 0) ejecutarInsertar();
                    else if (inputActivo == 1) ejecutarBuscar(1);
                    else if (inputActivo == 2) ejecutarBorrar(1);
                } else if (ev.text.unicode >= '0' && ev.text.unicode <= '9') {
                    if (valInput[inputActivo].size() < 2) {
                        string candidato = valInput[inputActivo] + (char)ev.text.unicode;
                        int num = atoi(candidato.c_str());
                        if (num >= 0 && num <= 99) {
                            valInput[inputActivo] = candidato;
                        }
                    } else {
                        msg = "Solo se admiten numeros positivos del 0 al 99.";
                    }
                }
            }

            if (ev.type == Event::MouseButtonPressed && ev.mouseButton.button == Mouse::Left) {
                Vector2f m = win.mapPixelToCoords(Vector2i(ev.mouseButton.x, ev.mouseButton.y), vistaFija);

                if (menuDesplegado != 0) {
                    bool acertoSub = false;
                    for (size_t i = 0; i < subBotones.size(); i++) {
                        if (subBotones[i].getGlobalBounds().contains(m)) {
                            acertoSub = true;
                            subResaltado = (int)i;
                            timerSubRes = 0.22f;
                            int cod = subAcciones[i];
                            if (cod == 101) ejecutarBuscar(1);
                            else if (cod == 102) ejecutarBuscar(2);
                            else if (cod == 103) ejecutarBuscar(3);
                            else if (cod == 201) ejecutarBorrar(1);
                            else if (cod == 202) ejecutarBorrar(2);
                            else if (cod == 301) ejecutarRecorrido(1);
                            else if (cod == 302) ejecutarRecorrido(2);
                            else if (cod == 303) ejecutarRecorrido(3);
                            break;
                        }
                    }
                    if (acertoSub) continue;
                }

                if (inpInsertar.getGlobalBounds().contains(m)) { inputActivo = 0; menuDesplegado = 0; }
                else if (inpBuscar.getGlobalBounds().contains(m)) { inputActivo = 1; }
                else if (inpBorrar.getGlobalBounds().contains(m)) { inputActivo = 2; }
                else if (btnInsertar.getGlobalBounds().contains(m)) { inputActivo = 0; menuDesplegado = 0; ejecutarInsertar(); }
                else if (btnBuscarMenu.getGlobalBounds().contains(m)) { inputActivo = 1; abrirSubmenu(1); }
                else if (btnBorrarMenu.getGlobalBounds().contains(m)) { inputActivo = 2; abrirSubmenu(2); }
                else if (btnRecorridosMenu.getGlobalBounds().contains(m)) { abrirSubmenu(3); }
                else if (btnAlturaFE.getGlobalBounds().contains(m)) {
                    menuDesplegado = 0;
                    alturaResaltada = true;
                    timerAlturaRes = 0.22f;
                    msg = "Altura del arbol: " + to_string(altura(raiz)) + " | FE raiz: " + to_string(factorEquilibrio(raiz));
                }
                else if (btnVelMenos.getGlobalBounds().contains(m)) { actualizarVel(sliderPos - 0.1f); }
                else if (btnVelMas.getGlobalBounds().contains(m)) { actualizarVel(sliderPos + 0.1f); }
                else if (zonaSlider.getGlobalBounds().contains(m)) {
                    arrastrandoVel = true;
                    actualizarVel((m.x - 900.0f) / 130.0f);
                }
                else {
                    menuDesplegado = 0;
                }
            }

            if (ev.type == Event::KeyPressed && ev.key.code == Keyboard::Escape) {
                menuDesplegado = 0;
                arrastrandoVel = false;
                msg = "Menu cerrado";
            }
        }

        float dt = clock.restart().asSeconds();
        animar(dt, raiz, msg);
        timerRes += dt;
        if (timerSubRes > 0.0f) {
            timerSubRes -= dt;
            if (timerSubRes <= 0.0f) subResaltado = -1;
        }
        if (timerAlturaRes > 0.0f) {
            timerAlturaRes -= dt;
            if (timerAlturaRes <= 0.0f) alturaResaltada = false;
        }

        int resaltar = -1;
        if (!camino.empty() && timerRes < camino.size() * (0.5f / velocidadAnim))
            resaltar = camino[(int)(timerRes / (0.5f / velocidadAnim))];

        win.clear(Color::White);
        dibujarArbol(win, resaltar);

        win.draw(barraSup);
        dibujarInput(win, inpInsertar, "0-99...", valInput[0], inputActivo == 0);
        dibujarBoton(win, btnInsertar, "Insertar", false, false);

        dibujarInput(win, inpBuscar, "0-99...", valInput[1], inputActivo == 1);
        dibujarBoton(win, btnBuscarMenu, "Buscar >", menuDesplegado == 1, false);

        dibujarInput(win, inpBorrar, "0-99...", valInput[2], inputActivo == 2);
        dibujarBoton(win, btnBorrarMenu, "Borrar >", menuDesplegado == 2, false);

        dibujarBoton(win, btnRecorridosMenu, "Recorridos >", menuDesplegado == 3, false);
        dibujarBoton(win, btnAlturaFE, "Altura / FE", alturaResaltada, false);

        dibujarBoton(win, btnVelMenos, "-", false, false);
        win.draw(barraVel);
        perillaVel.setOrigin(8.0f, 8.0f);
        perillaVel.setPosition(900.0f + sliderPos * 130.0f, 28.0f);
        win.draw(perillaVel);
        dibujarBoton(win, btnVelMas, "+", false, false);

        Text txtVel;
        txtVel.setFont(fuente);
        txtVel.setString("Vel: " + to_string((int)(velocidadAnim * 100)) + "%");
        txtVel.setCharacterSize(11);
        txtVel.setFillColor(Color(30, 65, 45));
        txtVel.setPosition(865.0f, 52.0f);
        win.draw(txtVel);

        for (size_t i = 0; i < subBotones.size(); i++) {
            dibujarBoton(win, subBotones[i], subEtiquetas[i], subResaltado == (int)i, false);
        }

        win.draw(barraInf);
        Text txtMsg;
        txtMsg.setFont(fuente);
        txtMsg.setString("Estado: " + msg);
        txtMsg.setCharacterSize(14);
        txtMsg.setFillColor(Color(242, 252, 245));
        txtMsg.setPosition(18.0f, WIN_H - 32.0f);
        win.draw(txtMsg);

        win.display();
    }

    liberar(raiz);
    return 0;
}
#endif
