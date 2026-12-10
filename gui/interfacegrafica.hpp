#pragma once
/// @file
/// Declaração da janela principal.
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

/// Janela principal da aplicação.
/// Coordena os arquivos WAV, a cadeia de filtros, a reprodução e os presets.
class InterfaceGrafica : public QMainWindow {
    Q_OBJECT

public:
    /// Monta a tela e abre o banco.
    explicit InterfaceGrafica(QWidget *parent = nullptr);
    ~InterfaceGrafica() override;

protected:
    /// Aceita arrastar arquivos .wav.
    void dragEnterEvent(QDragEnterEvent *evento) override;
    /// Carrega o .wav solto na janela.
    void dropEvent(QDropEvent *evento) override;

private slots:
    /// Escolhe o WAV de entrada.
    void escolherEntrada();
    /// Escolhe o arquivo de saída.
    void escolherSaida();
    /// Carrega e valida o WAV.
    void carregar();
    /// Salva o áudio processado.
    void exportar();

    /// Ajusta os sliders ao filtro escolhido.
    void aoMudarFiltro(int indice);
    /// Adiciona o filtro à cadeia.
    void aoAdicionarFiltro();
    /// Edita o filtro selecionado.
    void aoEditarFiltro();
    /// Remove o filtro selecionado.
    void aoRemoverFiltro();
    /// Limpa a cadeia.
    void aoLimparCadeia();

    /// Aplica o recorte e os filtros.
    void aoProcessar();

private:
    void atualizarValor(int i);
    /// Move o filtro: -1 sobe, +1 desce.
    void moverFiltro(int delta);
    void atualizarBotoesCadeia();
    /// Atualiza botões e rótulos.
    void atualizarEstado();
    /// Trava a tela durante o processamento.
    void definirOcupado(bool ocupado);
    /// Descarta o resultado antigo; retorna true se havia um.
    bool invalidarAudioAposAlterarCadeia();
    void atualizarMenuRecentes();
    /// Guarda os 5 arquivos mais recentes.
    void registrarArquivoRecente(const QString &caminho);
    void atualizarProgressoReproducao();
    void atualizarControlesCorte();
    /// Mostra na onda o intervalo digitado.
    void sincronizarOndaCorte();
    /// Abre ou cria o banco SQLite.
    void iniciarBanco();
    void atualizarPainelPresets();
    void atualizarListaPresets();
    /// Tela de login e cadastro.
    void entrarOuCadastrar();
    void sairDaConta();
    /// Salva a cadeia como preset.
    void salvarPreset();
    /// Troca a cadeia pelo preset escolhido.
    void carregarPreset();
    /// Exclui o preset escolhido.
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
