#ifndef FUNCIONES_H
#define FUNCIONES_H
#include <iostream>
#include <vector>
#include <queue>
#include <stack>
#include <string>
using namespace std;

struct Nodo { int dato; Nodo* izquierdo; Nodo* derecho; };

struct Accion {
    string tipo;
    int valor;
    int valor2;
    string detalle;
};
vector<Accion> acciones;

int altura(Nodo* r) {
    if (!r) return -1;
    int i = altura(r->izquierdo), d = altura(r->derecho);
    return (i > d ? i : d) + 1;
}

int factorEquilibrio(Nodo* r) {
    if (!r) return 0;
    return altura(r->izquierdo) - altura(r->derecho);
}

Nodo* rotacionIzquierda(Nodo* x, string &msg) {
    if (!x || !x->derecho) return x;
    Nodo* y = x->derecho;
    msg = "Balanceo AVL: Rotacion izquierda en " + to_string(x->dato) + " (sube " + to_string(y->dato) + ")";
    acciones.push_back({"ROTACION_IZQ", x->dato, y->dato, msg});
    x->derecho = y->izquierdo;
    y->izquierdo = x;
    return y;
}

Nodo* rotacionDerecha(Nodo* y, string &msg) {
    if (!y || !y->izquierdo) return y;
    Nodo* x = y->izquierdo;
    msg = "Balanceo AVL: Rotacion derecha en " + to_string(y->dato) + " (sube " + to_string(x->dato) + ")";
    acciones.push_back({"ROTACION_DER", y->dato, x->dato, msg});
    y->izquierdo = x->derecho;
    x->derecho = y;
    return x;
}

// CAMBIO: maxNiveles = 4 (niveles 0, 1, 2, 3)
Nodo* insertar(Nodo* raiz, int valor, string &msg, int nivelActual = 0, int maxNiveles = 4) {
    if (nivelActual >= maxNiveles) {
        msg = "Limite de 4 niveles alcanzado. No se inserto.";
        return raiz;
    }
    if (!raiz) {
        msg = "Insertado nodo " + to_string(valor);
        acciones.push_back({"INSERTAR", valor, 0, msg});
        return new Nodo{valor, NULL, NULL};
    }
    if (valor == raiz->dato) { msg = "La clave ya existe. No se inserto."; return raiz; }

    if (valor < raiz->dato) {
        if (!raiz->izquierdo && nivelActual + 1 >= maxNiveles) {
            msg = "Limite de 4 niveles alcanzado. No se inserto.";
            return raiz;
        }
        raiz->izquierdo = insertar(raiz->izquierdo, valor, msg, nivelActual + 1, maxNiveles);
    } else {
        if (!raiz->derecho && nivelActual + 1 >= maxNiveles) {
            msg = "Limite de 4 niveles alcanzado. No se inserto.";
            return raiz;
        }
        raiz->derecho = insertar(raiz->derecho, valor, msg, nivelActual + 1, maxNiveles);
    }

    int fe = factorEquilibrio(raiz);
    if (fe > 1 && raiz->izquierdo && valor < raiz->izquierdo->dato) {
        return rotacionDerecha(raiz, msg);
    }
    if (fe < -1 && raiz->derecho && valor > raiz->derecho->dato) {
        return rotacionIzquierda(raiz, msg);
    }
    if (fe > 1 && raiz->izquierdo && valor > raiz->izquierdo->dato) {
        string m1 = "Balanceo AVL: Doble rotacion Izquierda-Derecha en " + to_string(raiz->dato);
        acciones.push_back({"DOBLE_ID", raiz->dato, raiz->izquierdo->dato, m1});
        raiz->izquierdo = rotacionIzquierda(raiz->izquierdo, msg);
        Nodo* res = rotacionDerecha(raiz, msg);
        msg = m1;
        return res;
    }
    if (fe < -1 && raiz->derecho && valor < raiz->derecho->dato) {
        string m2 = "Balanceo AVL: Doble rotacion Derecha-Izquierda en " + to_string(raiz->dato);
        acciones.push_back({"DOBLE_DI", raiz->dato, raiz->derecho->dato, m2});
        raiz->derecho = rotacionDerecha(raiz->derecho, msg);
        Nodo* res = rotacionIzquierda(raiz, msg);
        msg = m2;
        return res;
    }
    return raiz;
}

vector<int> buscarBST(Nodo* r, int v) {
    vector<int> c;
    while (r) { c.push_back(r->dato); if (v == r->dato) break; r = (v < r->dato) ? r->izquierdo : r->derecho; }
    return c;
}

vector<int> buscarAnchura(Nodo* r, int v) {
    vector<int> c; if (!r) return c;
    queue<Nodo*> q; q.push(r);
    while (!q.empty()) {
        Nodo* n = q.front(); q.pop(); c.push_back(n->dato);
        if (n->dato == v) break;
        if (n->izquierdo) q.push(n->izquierdo);
        if (n->derecho) q.push(n->derecho);
    }
    return c;
}

vector<int> buscarProfundidad(Nodo* r, int v) {
    vector<int> c; stack<Nodo*> s; if (r) s.push(r);
    while (!s.empty()) {
        Nodo* n = s.top(); s.pop(); c.push_back(n->dato);
        if (n->dato == v) break;
        if (n->derecho) s.push(n->derecho);
        if (n->izquierdo) s.push(n->izquierdo);
    }
    return c;
}

Nodo* eliminar(Nodo* raiz, int valor, int metodo, string &msg) {
    if (!raiz) { msg = "Clave no encontrada para eliminar"; return NULL; }
    if (valor < raiz->dato) raiz->izquierdo = eliminar(raiz->izquierdo, valor, metodo, msg);
    else if (valor > raiz->dato) raiz->derecho = eliminar(raiz->derecho, valor, metodo, msg);
    else {
        if (!raiz->izquierdo && !raiz->derecho) {
            msg = "Nodo hoja eliminado";
            acciones.push_back({"ELIMINAR", raiz->dato, 0, msg});
            delete raiz; return NULL;
        }
        if (!raiz->izquierdo) {
            msg = "Nodo con un hijo eliminado";
            acciones.push_back({"ELIMINAR", raiz->dato, 0, msg});
            Nodo* a = raiz->derecho; delete raiz; return a;
        }
        if (!raiz->derecho) {
            msg = "Nodo con un hijo eliminado";
            acciones.push_back({"ELIMINAR", raiz->dato, 0, msg});
            Nodo* a = raiz->izquierdo; delete raiz; return a;
        }
        if (metodo == 1) {
            Nodo* p = raiz->izquierdo; while (p->derecho) p = p->derecho;
            msg = "Eliminado con mayor de los menores";
            acciones.push_back({"ELIMINAR", raiz->dato, p->dato, msg});
            raiz->dato = p->dato; raiz->izquierdo = eliminar(raiz->izquierdo, p->dato, metodo, msg);
        } else {
            Nodo* s = raiz->derecho; while (s->izquierdo) s = s->izquierdo;
            msg = "Eliminado con menor de los mayores";
            acciones.push_back({"ELIMINAR", raiz->dato, s->dato, msg});
            raiz->dato = s->dato; raiz->derecho = eliminar(raiz->derecho, s->dato, metodo, msg);
        }
    }
    if (!raiz) return NULL;
    int fe = factorEquilibrio(raiz);
    if (fe > 1) {
        if (factorEquilibrio(raiz->izquierdo) >= 0) return rotacionDerecha(raiz, msg);
        raiz->izquierdo = rotacionIzquierda(raiz->izquierdo, msg);
        return rotacionDerecha(raiz, msg);
    }
    if (fe < -1) {
        if (factorEquilibrio(raiz->derecho) <= 0) return rotacionIzquierda(raiz, msg);
        raiz->derecho = rotacionDerecha(raiz->derecho, msg);
        return rotacionIzquierda(raiz, msg);
    }
    return raiz;
}

void preorden(Nodo* r, vector<int>& o) { if (!r) return; o.push_back(r->dato); preorden(r->izquierdo, o); preorden(r->derecho, o); }
void inorden(Nodo* r, vector<int>& o) { if (!r) return; inorden(r->izquierdo, o); o.push_back(r->dato); inorden(r->derecho, o); }
void postorden(Nodo* r, vector<int>& o) { if (!r) return; postorden(r->izquierdo, o); postorden(r->derecho, o); o.push_back(r->dato); }
void liberar(Nodo* r) { if (!r) return; liberar(r->izquierdo); liberar(r->derecho); delete r; }
#endif
