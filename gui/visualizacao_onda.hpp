#pragma once
/// @file
/// Desenho da forma de onda.

#include "dados_audio.hpp"

#include <QColor>
#include <QPainter>
#include <QPaintEvent>
#include <QMouseEvent>
#include <QPen>
#include <QVector>
#include <QWidget>

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <functional>
#include <utility>

/// Mostra a forma de onda e permite selecionar um intervalo para recorte.
/// Usa um resumo das amplitudes sem modificar o áudio original.
class VisualizacaoOnda final : public QWidget {
public:
    explicit VisualizacaoOnda(const QColor &cor, QWidget *parent = nullptr)
        : QWidget(parent), corOnda(cor) {
        setMinimumHeight(100);
        setMouseTracking(true);
        setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);
    }

    void limpar() {
        faixas.clear();
        arrastando = Alca::Nenhuma;
        inicioSelecao = 0.0;
        fimSelecao = 1.0;
        unsetCursor();
        update();
    }

    // Usado somente no editor de recorte; as ondas normais continuam como antes.
    void habilitarSelecao(bool habilitar) {
        selecaoHabilitada = habilitar;
        if (!habilitar) {
            arrastando = Alca::Nenhuma;
            unsetCursor();
        }
        update();
    }

    /// Trecho selecionado, de 0 a 1.
    void definirSelecao(double inicio, double fim) {
        inicioSelecao = std::clamp(inicio, 0.0, 1.0);
        fimSelecao = std::clamp(fim, inicioSelecao, 1.0);
        update();
    }

    // Recebe inicio e fim entre 0 e 1. O formulario decide o que fazer.
    void aoMoverSelecao(std::function<void(double, double)> funcao) {
        quandoMoverSelecao = std::move(funcao);
    }

    /// Calcula as faixas de amplitude utilizadas no desenho da onda.
    void definirAudio(const DadosAudio &audio) {
        const int16_t *amostras = audio.get_amostras();
        const uint32_t total = audio.get_num_amostras();
        if (!amostras || total == 0) {
            limpar();
            return;
        }

        // Agrupa as amostras em até 768 faixas para simplificar o desenho da onda.
        const uint32_t quantidade = std::min<uint32_t>(768, total);
        QVector<Faixa> resumo(static_cast<qsizetype>(quantidade));
        for (uint32_t i = 0; i < total; ++i) {
            const uint32_t posicao = static_cast<uint32_t>(
                (static_cast<uint64_t>(i) * quantidade) / total);
            const float amplitude = std::abs(static_cast<float>(amostras[i])) / 32768.0f;
            Faixa &faixa = resumo[static_cast<qsizetype>(posicao)];
            faixa.pico = std::max(faixa.pico, amplitude);
            faixa.somaQuadrados += static_cast<double>(amplitude) * amplitude;
            ++faixa.contagem;
        }

        for (Faixa &faixa : resumo) {
            if (faixa.contagem > 0) {
                const float mediaQuadratica = static_cast<float>(
                    std::sqrt(faixa.somaQuadrados / faixa.contagem));
                faixa.nivel = std::clamp(
                    0.55f * mediaQuadratica + 0.45f * faixa.pico, 0.0f, 1.0f);
            }
        }
        faixas = std::move(resumo);
        update();
    }

protected:
    void paintEvent(QPaintEvent *) override {
        QPainter pintor(this);
        pintor.fillRect(rect(), QColor(12, 12, 11));
        const QRect area = rect().adjusted(7, 7, -7, -7);
        if (area.width() < 12 || area.height() < 12)
            return;

        pintor.setPen(QColor(48, 48, 41));
        pintor.drawRoundedRect(area.adjusted(0, 0, -1, -1), 5, 5);
        if (faixas.isEmpty()) {
            pintor.setPen(QColor(152, 152, 142));
            pintor.drawText(area, Qt::AlignCenter, "Sem amostras para exibir");
            return;
        }

        // Barras finas, espelhadas no centro, com um pixel de separacao.
        const int passo = 3;
        const int larguraBarra = 2;
        const int larguraUtil = area.width() - 10;
        const int barras = std::max(1, larguraUtil / passo);
        const int centro = area.center().y();
        const int alturaMaxima = std::max(1, (area.height() - 10) / 2);
        const uint64_t totalFaixas = static_cast<uint64_t>(faixas.size());

        for (int coluna = 0; coluna < barras; ++coluna) {
            const qsizetype inicio = static_cast<qsizetype>(
                (static_cast<uint64_t>(coluna) * totalFaixas) / barras);
            const qsizetype fim = static_cast<qsizetype>(
                (static_cast<uint64_t>(coluna + 1) * totalFaixas) / barras);
            float nivel = 0.0f;
            for (qsizetype i = inicio;
                 i < std::max(inicio + 1, fim) && i < faixas.size(); ++i) {
                nivel = std::max(nivel, faixas[i].nivel);
            }
            // Realca volumes baixos apenas no desenho, sem alterar o som.
            const float alturaVisual = std::sqrt(nivel);
            const int metade = std::max(1, static_cast<int>(alturaVisual * alturaMaxima));
            const int x = area.left() + 5 + coluna * passo;
            pintor.fillRect(x, centro - metade, larguraBarra, 2 * metade + 1, corOnda);
        }

        if (selecaoHabilitada) {
            const int xInicio = posicaoPixel(inicioSelecao, area);
            const int xFim = posicaoPixel(fimSelecao, area);
            // Escurece apenas as partes fora da selecao; nao toca no WAV.
            pintor.fillRect(QRect(area.left(), area.top(),
                                  std::max(0, xInicio - area.left()), area.height()),
                            QColor(0, 0, 0, 160));
            pintor.fillRect(QRect(xFim, area.top(),
                                  std::max(0, area.right() - xFim + 1), area.height()),
                            QColor(0, 0, 0, 160));
            pintor.fillRect(QRect(xInicio, area.top(),
                                  std::max(0, xFim - xInicio), area.height()),
                            QColor(240, 210, 85, 28));
            for (int x : {xInicio, xFim}) {
                pintor.fillRect(QRect(x - 4, area.top() + 2, 9, 17),
                                QColor(242, 221, 121));
                pintor.setPen(QPen(QColor(242, 221, 121), 2));
                pintor.drawLine(x, area.top() + 19, x, area.bottom() - 1);
                pintor.setPen(QPen(QColor(22, 22, 22), 1));
                pintor.drawLine(x, area.top() + 6, x, area.top() + 15);
            }
        }
    }

    void mousePressEvent(QMouseEvent *evento) override {
        if (!selecaoHabilitada || faixas.isEmpty() || evento->button() != Qt::LeftButton) {
            QWidget::mousePressEvent(evento);
            return;
        }
        const QRect area = rect().adjusted(7, 7, -7, -7);
        const int x = static_cast<int>(evento->position().x());
        const int a = posicaoPixel(inicioSelecao, area);
        const int b = posicaoPixel(fimSelecao, area);
        arrastando = std::abs(x - a) <= std::abs(x - b) ? Alca::Inicio : Alca::Fim;
        setCursor(Qt::SizeHorCursor);
        moverAlca(x, area);
        evento->accept();
    }

    void mouseMoveEvent(QMouseEvent *evento) override {
        if (!selecaoHabilitada || faixas.isEmpty()) {
            QWidget::mouseMoveEvent(evento);
            return;
        }
        const QRect area = rect().adjusted(7, 7, -7, -7);
        const int x = static_cast<int>(evento->position().x());
        if (arrastando != Alca::Nenhuma && (evento->buttons() & Qt::LeftButton)) {
            moverAlca(x, area);
        } else {
            const int a = posicaoPixel(inicioSelecao, area);
            const int b = posicaoPixel(fimSelecao, area);
            if (std::min(std::abs(x - a), std::abs(x - b)) <= 12)
                setCursor(Qt::SizeHorCursor);
            else
                unsetCursor();
        }
        evento->accept();
    }

    void mouseReleaseEvent(QMouseEvent *evento) override {
        if (evento->button() == Qt::LeftButton && arrastando != Alca::Nenhuma) {
            arrastando = Alca::Nenhuma;
            unsetCursor();
            evento->accept();
            return;
        }
        QWidget::mouseReleaseEvent(evento);
    }

private:
    enum class Alca { Nenhuma, Inicio, Fim };

    static int posicaoPixel(double fracao, const QRect &area) {
        const int esquerda = area.left() + 5;
        const int largura = std::max(1, area.width() - 10);
        return esquerda + static_cast<int>(std::lround(
            std::clamp(fracao, 0.0, 1.0) * largura));
    }

    /// Move a alça sem cruzar a outra.
    void moverAlca(int pixel, const QRect &area) {
        const int esquerda = area.left() + 5;
        const double largura = static_cast<double>(std::max(1, area.width() - 10));
        const double fracao = std::clamp((pixel - esquerda) / largura, 0.0, 1.0);
        const double separacao = std::min(1.0, 2.0 / largura);
        if (arrastando == Alca::Inicio)
            inicioSelecao = std::clamp(fracao, 0.0, std::max(0.0, fimSelecao - separacao));
        else if (arrastando == Alca::Fim)
            fimSelecao = std::clamp(fracao, std::min(1.0, inicioSelecao + separacao), 1.0);
        if (quandoMoverSelecao)
            quandoMoverSelecao(inicioSelecao, fimSelecao);
        update();
    }

    struct Faixa {
        float pico = 0.0f;
        double somaQuadrados = 0.0;
        uint32_t contagem = 0;
        float nivel = 0.0f;
    };

    QColor corOnda;
    QVector<Faixa> faixas;
    bool selecaoHabilitada = false;
    double inicioSelecao = 0.0;
    double fimSelecao = 1.0;
    Alca arrastando = Alca::Nenhuma;
    std::function<void(double, double)> quandoMoverSelecao;
};
