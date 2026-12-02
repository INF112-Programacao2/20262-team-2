#include <QApplication>
#include "interfacegrafica.hpp"

int main(int argc, char *argv[]) {
    QApplication app(argc, argv);
    QApplication::setOrganizationName("INF112");
    QApplication::setApplicationName("Na Escuta");

    InterfaceGrafica janela;
    janela.show();

    return app.exec();
}
