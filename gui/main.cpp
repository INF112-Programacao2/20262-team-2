/// @file
/// Início da interface gráfica.
#include <QApplication>
#include "interfacegrafica.hpp"

/// Abre a janela principal.
int main(int argc, char *argv[]) {
    QApplication app(argc, argv);
    QApplication::setOrganizationName("INF112");
    QApplication::setApplicationName("Na Escuta");

    InterfaceGrafica janela;
    janela.show();

    return app.exec();
}
