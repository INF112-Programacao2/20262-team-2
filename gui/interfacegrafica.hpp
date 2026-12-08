#pragma once
#include <QMainWindow>
#include <QString>
#include <memory>
#include <cstdint>

class DadosAudio;
class GerenciadorBancoDados;

class QDialog;
class QLineEdit;
class QDragEnterEvent;
class QDropEvent;
class QMenu;
class QTimer;
class QComboBox;
class QCheckBox;
class QDoubleSpinBox;
class QSlider;
class QLabel;
class QListWidget;
class QPushButton;
class VisualizacaoOnda;
class ReprodutorAudio;

class InterfaceGrafica : public QMainWindow {
    Q_OBJECT

public:
    explicit InterfaceGrafica(QWidget *parent = nullptr);
    ~InterfaceGrafica() override;

protected:
    void dragEnterEvent(QDragEnterEvent *evento) override;
    void dropEvent(QDropEvent *evento) override;

private slots:
    void escolherEntrada();
    void escolherSaida();
    void carregar();
    void exportar();

    void aoMudarFiltro(int indice);
    void aoAdicionarFiltro();
    void aoEditarFiltro();
    void aoRemoverFiltro();
    void aoLimparCadeia();

    void aoProcessar();

private:
    void atualizarValor(int i);
    void moverFiltro(int delta);
    void atualizarBotoesCadeia();
    void atualizarEstado();
    void definirOcupado(bool ocupado);
    bool invalidarAudioAposAlterarCadeia();
    void atualizarMenuRecentes();
    void registrarArquivoRecente(const QString &caminho);
    void atualizarProgressoReproducao();
    void atualizarControlesCorte();
    void sincronizarOndaCorte();
    void iniciarBanco();
    void atualizarPainelPresets();
    void atualizarListaPresets();
    void entrarOuCadastrar();
    void sairDaConta();
    void salvarPreset();
    void carregarPreset();
    void excluirPreset();

    // Arquivos
    QLineEdit *campoEntrada;
    QMenu *menuRecentes;
    QString ultimaSaidaAutomatica;
    QLineEdit *campoSaida;
    QLabel *rotuloInfoAudio;
    QLabel *rotuloEstadoAudio;
    QPushButton *botaoExportar;

    // Escolha de filtro e parâmetros (até 2 por filtro)
    QComboBox *comboFiltros;
    QPushButton *botaoAdicionar;
    QLabel *rotuloParam[2];
    QSlider *slider[2];
    QLabel *valorParam[2];

    // Cadeia de filtros
    QListWidget *listaCadeia;
    QPushButton *botaoSubir;
    QPushButton *botaoDescer;
    QPushButton *botaoEditar;
    QPushButton *botaoRemover;
    QPushButton *botaoLimpar;

    // Login independente e presets em janela dedicada; banco continua no nucleo.
    QDialog *dialogoBiblioteca = nullptr;
    QPushButton *botaoAbrirBiblioteca = nullptr;
    QLabel *rotuloContaCabecalho = nullptr;
    QLabel *rotuloAjudaPresets = nullptr;
    std::unique_ptr<GerenciadorBancoDados> banco;
    int64_t usuarioId = 0;
    QString nomeUsuario;
    QLabel *rotuloConta;
    QComboBox *comboPresets;
    QPushButton *botaoSair;
    QPushButton *botaoSalvarPreset;
    QPushButton *botaoCarregarPreset;
    QPushButton *botaoExcluirPreset;

    // Processamento
    QPushButton *botaoProcessar;
    QCheckBox *caixaCorte;
    QCheckBox *corteAteOFim;
    QDoubleSpinBox *inicioCorte;
    QDoubleSpinBox *fimCorte;
    QComboBox *modoCorte;
    VisualizacaoOnda *ondaCorte;
    VisualizacaoOnda *ondaOriginal;
    VisualizacaoOnda *ondaProcessada;
    QPushButton *botaoOuvirOriginal;
    QPushButton *botaoOuvirProcessado;
    QPushButton *botaoPausarAudio;
    QPushButton *botaoContinuarAudio;
    QPushButton *botaoPararAudio;
    QSlider *sliderProgresso;
    QLabel *rotuloTempo;
    QTimer *timerProgresso;
    ReprodutorAudio *reprodutor = nullptr;  // criado apenas com Qt Multimedia disponível
    std::unique_ptr<DadosAudio> audioCarregado;
    std::unique_ptr<DadosAudio> audioResultado;
    bool arquivoCarregado = false;
    QString caminhoCarregado;   // arquivo realmente carregado (o campo de texto pode ser editado depois)
    bool ocupado = false;
    bool audioProcessado = false;
};
