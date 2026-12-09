/// @file
/// Montagem da tela e eventos.
#include "interfacegrafica.hpp"
#include "catalogo_filtros.hpp"
#include "ponte_filtros.hpp"
#include "visualizacao_onda.hpp"
#ifndef GUI_COM_AUDIO
#define GUI_COM_AUDIO 0
#endif
#if GUI_COM_AUDIO
#include "reprodutor_audio.hpp"
#endif
#include "gerenciador_arquivo_WAV.hpp"
#include "dados_audio.hpp"
#include "cortador_audio.hpp"
#include "recorte_audio_gui.hpp"
#include "preset_conversao_gui.hpp"
#include "gerenciador_banco_dados.hpp"
#include <exception>
#include <memory>
#include <stdexcept>
#include <utility>
#include <QComboBox>
#include <QCheckBox>
#include <QDoubleSpinBox>
#include <QApplication>
#include <QAction>
#include <QCoreApplication>
#include <QDir>
#include <QDragEnterEvent>
#include <QDropEvent>
#include <QEventLoop>
#include <QDialog>
#include <QDialogButtonBox>
#include <QFormLayout>
#include <QFileDialog>
#include <QFileInfo>
#include <QInputDialog>
#include <QStandardPaths>
#include <QFont>
#include <QFrame>
#include <QIcon>
#include <QGridLayout>
#include <QGroupBox>
#include <QHBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QListWidget>
#include <QMessageBox>
#include <QMenu>
#include <QMimeData>
#include <QProgressDialog>
#include <QSettings>
#include <QShortcut>
#include <QPixmap>
#include <QPushButton>
#include <QScrollArea>
#include <QSignalBlocker>
#include <QSlider>
#include <QSpinBox>
#include <QStatusBar>
#include <QStyle>
#include <QTimer>
#include <QUrl>
#include <QStringList>
#include <QVariantList>
#include <QVBoxLayout>
#include <QWidget>

namespace {

// Remove espaços e aspas nas pontas (o Windows põe aspas em "Copiar como caminho")
/// Tira espaços e aspas do caminho.
QString limparCaminho(QString caminho) {
    caminho = caminho.trimmed();
    if (caminho.size() >= 2 && caminho.startsWith('"') && caminho.endsWith('"'))
        caminho = caminho.mid(1, caminho.size() - 2);
    return caminho.trimmed();
}

/// Formata o tempo como mm:ss.
QString textoTempo(qint64 ms) {
    const qint64 segundos = ms / 1000;
    return QString("%1:%2").arg(segundos / 60, 2, 10, QChar('0'))
        .arg(segundos % 60, 2, 10, QChar('0'));
}

// Texto exibido na cadeia, derivado dos parâmetros salvos no item.
/// Texto do filtro na lista.
QString descricaoDoFiltro(const FiltroDef &f, const QVariantList &dados) {
    QStringList partes;
    for (int i = 0; i < f.parametros.size(); ++i) {
        const ParametroDef &p = f.parametros[i];
        const int valor = i + 1 < dados.size() ? dados[i + 1].toInt() : p.padrao;
        partes << p.nome + ": " + QString::number(valor) + p.unidade;
    }
    return partes.isEmpty() ? f.nome : f.nome + " (" + partes.join(", ") + ")";
}

} // namespace

InterfaceGrafica::~InterfaceGrafica() = default;

/// Cria os componentes e conecta os sinais.
InterfaceGrafica::InterfaceGrafica(QWidget *parent) : QMainWindow(parent) {
    setWindowTitle("Na Escuta?");
    setWindowIcon(QIcon(":/na_escuta/logo.png"));
    resize(940, 760);
    setMinimumSize(680, 520);
    setFont(QFont("Segoe UI", 10));
    setAcceptDrops(true);

    // A identidade permanece fixa; o formulario rola embaixo dela.
    QWidget *raiz = new QWidget(this);
    QVBoxLayout *estrutura = new QVBoxLayout(raiz);
    estrutura->setContentsMargins(0, 0, 0, 0);
    estrutura->setSpacing(0);

    QFrame *cabecalho = new QFrame(raiz);
    cabecalho->setObjectName("cabecalhoMarca");
    QHBoxLayout *linhaMarca = new QHBoxLayout(cabecalho);
    linhaMarca->setContentsMargins(22, 9, 22, 9);
    linhaMarca->setSpacing(14);
    QLabel *logo = new QLabel(cabecalho);
    logo->setObjectName("logoMarca");
    logo->setFixedSize(100, 78);
    logo->setAlignment(Qt::AlignCenter);
    logo->setAccessibleName("Logo do Na Escuta?");
    const QPixmap imagemLogo(":/na_escuta/logo.png");
    if (!imagemLogo.isNull())
        logo->setPixmap(imagemLogo.scaled(96, 74, Qt::KeepAspectRatio, Qt::SmoothTransformation));
    linhaMarca->addWidget(logo);
    QVBoxLayout *titulos = new QVBoxLayout();
    titulos->setSpacing(2);
    QLabel *titulo = new QLabel("Na Escuta?", cabecalho);
    titulo->setObjectName("tituloMarca");
    QLabel *subtitulo = new QLabel("Processamento digital de áudio", cabecalho);
    subtitulo->setObjectName("subtituloMarca");
    QLabel *curso = new QLabel("INF112 · Programação II", cabecalho);
    curso->setObjectName("cursoMarca");
    titulos->addWidget(titulo);
    titulos->addWidget(subtitulo);
    titulos->addWidget(curso);
    linhaMarca->addLayout(titulos, 1);

    // Entrada e cadastro ficam no cabecalho; presets so aparecem apos login.
    QVBoxLayout *acessoConta = new QVBoxLayout();
    acessoConta->setSpacing(4);
    rotuloContaCabecalho = new QLabel("Visitante", cabecalho);
    rotuloContaCabecalho->setObjectName("statusBibliotecaCabecalho");
    rotuloContaCabecalho->setAlignment(Qt::AlignRight | Qt::AlignVCenter);
    rotuloContaCabecalho->setMaximumWidth(165);
    botaoAbrirBiblioteca = new QPushButton("Entrar / Cadastrar", cabecalho);
    botaoAbrirBiblioteca->setObjectName("botaoBiblioteca");
    botaoAbrirBiblioteca->setToolTip("Entre ou crie uma conta para acessar seus presets");
    botaoSair = new QPushButton("Sair", cabecalho);
    botaoSair->setObjectName("botaoSairCabecalho");
    botaoSair->setToolTip("Desconectar da conta atual");
    botaoSair->hide();
    QHBoxLayout *acoesConta = new QHBoxLayout();
    acoesConta->setSpacing(6);
    acoesConta->addWidget(botaoAbrirBiblioteca);
    acoesConta->addWidget(botaoSair);
    acessoConta->addWidget(rotuloContaCabecalho);
    acessoConta->addLayout(acoesConta);
    linhaMarca->addLayout(acessoConta);

    QLabel *logoUfv = new QLabel(cabecalho);
    logoUfv->setObjectName("logoUfv");
    logoUfv->setFixedSize(96, 66);
    logoUfv->setAlignment(Qt::AlignCenter);
    logoUfv->setAccessibleName("Logo da Universidade Federal de Viçosa");
    const QPixmap imagemUfv(":/na_escuta/ufv.png");
    if (!imagemUfv.isNull())
        logoUfv->setPixmap(imagemUfv.scaled(92, 62, Qt::KeepAspectRatio, Qt::SmoothTransformation));
    linhaMarca->addWidget(logoUfv, 0, Qt::AlignRight | Qt::AlignVCenter);
    estrutura->addWidget(cabecalho);

    QScrollArea *areaRolagem = new QScrollArea(raiz);
    areaRolagem->setObjectName("areaRolagem");
    areaRolagem->setWidgetResizable(true);
    areaRolagem->setVerticalScrollBarPolicy(Qt::ScrollBarAsNeeded);
    areaRolagem->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    QWidget *central = new QWidget(areaRolagem);
    central->setObjectName("conteudoPrincipal");
    QVBoxLayout *layout = new QVBoxLayout(central);
    layout->setContentsMargins(20, 12, 20, 16);
    layout->setSpacing(10);
    areaRolagem->setWidget(central);
    estrutura->addWidget(areaRolagem, 1);
    setCentralWidget(raiz);

    // Identidade visual em Qt Widgets; sem alterar o nucleo de processamento.
    setStyleSheet(R"QSS(
        QMainWindow, QWidget#conteudoPrincipal, QWidget#qt_scrollarea_viewport {
            background-color: #101010;
            color: #F5F5F5;
        }
        QFrame#cabecalhoMarca {
            background: #090909;
            border-bottom: 1px solid #343434;
        }
        QLabel#logoMarca { background: transparent; }
        QLabel#logoUfv { background: transparent; }
        QLabel#tituloMarca { color: #FFFFFF; font-size: 26px; font-weight: bold; }
        QLabel#subtituloMarca { color: #B7B7B7; font-size: 12px; }
        QLabel#cursoMarca { color: #C7C7C7; font-size: 10px; }
        QLabel#statusBibliotecaCabecalho { color: #B7B7B7; font-size: 11px; }
        QPushButton#botaoBiblioteca {
            color: #151515; background: #E5E5E5; border: 1px solid #E5E5E5;
            border-radius: 7px; padding: 7px 12px; font-weight: bold;
        }
        QPushButton#botaoBiblioteca:hover { background: #FFFFFF; }
        QPushButton#botaoSairCabecalho {
            color: #E5E5E5; background: #282828; border: 1px solid #545454;
            border-radius: 7px; padding: 7px 10px;
        }
        QPushButton#botaoSairCabecalho:hover { background: #3A3A3A; }
        QScrollArea#areaRolagem { border: none; background: #101010; }
        QLabel { color: #E8E8E8; }
        QLabel#textoAjuda { color: #A5A5A5; font-size: 11px; }
        QLabel#estadoAudio { color: #D9D9D9; }
        QFrame#resumoEntrada {
            background-color: #171717;
            border: 1px solid #393939;
            border-radius: 7px;
        }
        QLabel#tituloResumoAudio { color: #F2F2F2; font-size: 11px; font-weight: 600; }
        QGroupBox {
            color: #F0F0F0;
            font-weight: 600;
            background-color: #1E1E1E;
            border: 1px solid #414141;
            border-radius: 10px;
            margin-top: 16px;
            padding: 10px 12px 9px 12px;
        }
        QGroupBox::title {
            subcontrol-origin: margin;
            subcontrol-position: top left;
            left: 14px;
            padding: 0px 7px;
            color: #F5F5F5;
        }
        QLineEdit, QComboBox, QSpinBox, QDoubleSpinBox, QListWidget {
            color: #F2F2F2;
            background-color: #141414;
            border: 1px solid #4B4B4B;
            border-radius: 7px;
            padding: 6px 9px;
            selection-background-color: #626262;
        }
        QLineEdit:focus, QComboBox:focus, QSpinBox:focus, QDoubleSpinBox:focus, QListWidget:focus {
            border: 1px solid #C7C7C7;
        }
        QComboBox::drop-down { border: none; width: 25px; }
        QComboBox QAbstractItemView {
            background: #222222; color: #F2F2F2;
            border: 1px solid #505050; selection-background-color: #575757;
        }
        QListWidget::item { padding: 6px 8px; }
        QListWidget::item:selected { background: #575757; border-radius: 4px; }
        QPushButton {
            color: #F0F0F0;
            background: #303030;
            border: 1px solid #505050;
            border-radius: 7px;
            padding: 6px 10px;
            min-height: 18px;
        }
        QPushButton:hover { background: #424242; border-color: #797979; }
        QPushButton:pressed { background: #252525; }
        QPushButton:disabled { color: #888888; background: #292929; border-color: #373737; }
        QPushButton#botaoPrimario {
            color: #111111; background: #E5E5E5; border: 1px solid #E5E5E5;
            font-weight: 700;
        }
        QPushButton#botaoPrimario:hover { background: #FFFFFF; }
        QPushButton#botaoPrimario:disabled {
            color: #858585; background: #333333; border-color: #333333;
        }
        QPushButton#botaoPerigo { color: #D3D3D3; }
        QSlider::groove:horizontal { height: 5px; border-radius: 2px; background: #555555; }
        QSlider::sub-page:horizontal { background: #BDBDBD; border-radius: 2px; }
        QSlider::handle:horizontal {
            background: #F5F5F5; border: 2px solid #B5B5B5;
            width: 14px; margin: -6px 0; border-radius: 8px;
        }
        QScrollBar:vertical { background: #101010; width: 12px; margin: 0; }
        QScrollBar::handle:vertical { background: #626262; border-radius: 5px; min-height: 24px; margin: 2px; }
        QScrollBar::add-line:vertical, QScrollBar::sub-line:vertical { height: 0; }
        QStatusBar { background: #090909; color: #C5C5C5; border-top: 1px solid #343434; }
        QToolTip { color: #F3F3F3; background: #303030; border: 1px solid #666666; }
    )QSS");

    // ----- 01. Selecao do WAV -----
    QGroupBox *grupoEntrada = new QGroupBox("01  ·  Arquivo de entrada", central);
    QVBoxLayout *layoutEntrada = new QVBoxLayout(grupoEntrada);
    layoutEntrada->setSpacing(7);
    QLabel *ajudaEntrada = new QLabel("Selecione um arquivo WAV para carregar e processar.", grupoEntrada);
    ajudaEntrada->setObjectName("textoAjuda");
    layoutEntrada->addWidget(ajudaEntrada);
    QHBoxLayout *linhaEntrada = new QHBoxLayout();
    campoEntrada = new QLineEdit(grupoEntrada);
    campoEntrada->setAcceptDrops(false);
    campoEntrada->setPlaceholderText("Selecione um arquivo .wav");
    QPushButton *botaoProcurarEntrada = new QPushButton("Procurar...", grupoEntrada);
    QPushButton *botaoCarregar = new QPushButton("Carregar WAV", grupoEntrada);
    QPushButton *botaoRecentes = new QPushButton("Recentes", grupoEntrada);
    menuRecentes = new QMenu(botaoRecentes);
    botaoRecentes->setMenu(menuRecentes);
    connect(menuRecentes, &QMenu::aboutToShow, this, &InterfaceGrafica::atualizarMenuRecentes);
    botaoCarregar->setObjectName("botaoPrimario");
    linhaEntrada->addWidget(campoEntrada, 1);
    linhaEntrada->addWidget(botaoProcurarEntrada);
    linhaEntrada->addWidget(botaoRecentes);
    linhaEntrada->addWidget(botaoCarregar);
    layoutEntrada->addLayout(linhaEntrada);
    layout->addWidget(grupoEntrada);

    // Os metadados ficam ao lado da entrada, sem ocupar uma secao separada.
    // Os mesmos rotulos continuam atualizados pela logica existente da GUI.
    QFrame *resumoEntrada = new QFrame(grupoEntrada);
    resumoEntrada->setObjectName("resumoEntrada");
    QVBoxLayout *layoutInfo = new QVBoxLayout(resumoEntrada);
    layoutInfo->setContentsMargins(10, 7, 10, 7);
    layoutInfo->setSpacing(3);
    QLabel *tituloResumo = new QLabel("Informações do áudio", resumoEntrada);
    tituloResumo->setObjectName("tituloResumoAudio");
    rotuloInfoAudio = new QLabel("Nenhum arquivo WAV carregado.", resumoEntrada);
    rotuloInfoAudio->setWordWrap(true);
    rotuloEstadoAudio = new QLabel("Estado: aguardando carregamento.", resumoEntrada);
    rotuloEstadoAudio->setWordWrap(true);
    rotuloEstadoAudio->setObjectName("estadoAudio");
    layoutInfo->addWidget(tituloResumo);
    layoutInfo->addWidget(rotuloInfoAudio);
    layoutInfo->addWidget(rotuloEstadoAudio);
    layoutEntrada->addWidget(resumoEntrada);


    // ----- Grupo: escolha do filtro -----
    QGroupBox *grupoFiltros = new QGroupBox("03  ·  Configurar filtros", central);
    QVBoxLayout *layoutFiltros = new QVBoxLayout(grupoFiltros);
    layoutFiltros->setSpacing(6);

    comboFiltros = new QComboBox(grupoFiltros);
    for (const FiltroDef &f : catalogoFiltros())
        comboFiltros->addItem(filtroDisponivel(f.tipo) ? f.nome : f.nome + " (em breve)");
    layoutFiltros->addWidget(comboFiltros);

    QGridLayout *grade = new QGridLayout();
    for (int i = 0; i < 2; ++i) {
        rotuloParam[i] = new QLabel(grupoFiltros);
        slider[i] = new QSlider(Qt::Horizontal, grupoFiltros);
        valorParam[i] = new QLabel(grupoFiltros);
        valorParam[i]->setMinimumWidth(80);
        grade->addWidget(rotuloParam[i], i, 0);
        grade->addWidget(slider[i], i, 1);
        grade->addWidget(valorParam[i], i, 2);
    }
    grade->setColumnStretch(1, 1);
    layoutFiltros->addLayout(grade);

    botaoAdicionar = new QPushButton("Adicionar à cadeia", grupoFiltros);
    botaoAdicionar->setObjectName("botaoPrimario");
    layoutFiltros->addWidget(botaoAdicionar);
    layout->addWidget(grupoFiltros);

    // ----- Grupo: cadeia de filtros -----
    QGroupBox *grupoCadeia = new QGroupBox("04  ·  Cadeia de filtros (ordem de cima para baixo)", central);
    QVBoxLayout *layoutCadeia = new QVBoxLayout(grupoCadeia);
    layoutCadeia->setSpacing(6);

    listaCadeia = new QListWidget(grupoCadeia);
    listaCadeia->setMinimumHeight(100);
    listaCadeia->setMaximumHeight(140);
    layoutCadeia->addWidget(listaCadeia);

    // Uma barra unica de acoes deixa a cadeia mais compacta e clara.
    QHBoxLayout *botoesCadeia = new QHBoxLayout();
    botoesCadeia->setSpacing(6);
    botaoSubir   = new QPushButton("Subir", grupoCadeia);
    botaoDescer  = new QPushButton("Descer", grupoCadeia);
    botaoEditar  = new QPushButton("Editar parâmetros", grupoCadeia);
    botaoRemover = new QPushButton("Remover", grupoCadeia);
    botaoLimpar  = new QPushButton("Limpar tudo", grupoCadeia);
    botaoRemover->setObjectName("botaoPerigo");
    botaoLimpar->setObjectName("botaoPerigo");
    botoesCadeia->addWidget(botaoSubir, 1);
    botoesCadeia->addWidget(botaoDescer, 1);
    botoesCadeia->addWidget(botaoEditar, 2);
    botoesCadeia->addWidget(botaoRemover, 1);
    botoesCadeia->addWidget(botaoLimpar, 1);
    layoutCadeia->addLayout(botoesCadeia);

    // Janela exclusiva de presets; login/cadastro utiliza dialogo separado.
    // O banco permanece a cargo do GerenciadorBancoDados do nucleo.
    dialogoBiblioteca = new QDialog(this);
    dialogoBiblioteca->setObjectName("janelaBiblioteca");
    dialogoBiblioteca->setWindowTitle("Meus presets · Na Escuta?");
    dialogoBiblioteca->setWindowFlag(Qt::WindowContextHelpButtonHint, false);
    dialogoBiblioteca->setMinimumWidth(490);
    dialogoBiblioteca->resize(560, 340);
    dialogoBiblioteca->setStyleSheet(R"QSS(
        QDialog#janelaBiblioteca { background: #131313; color: #F1F1F1; }
        QDialog#janelaBiblioteca QLabel { color: #E7E7E7; }
        QDialog#janelaBiblioteca QLabel#tituloBiblioteca {
            color: #FFFFFF; font-size: 20px; font-weight: bold;
        }
        QDialog#janelaBiblioteca QLabel#subtituloBiblioteca,
        QDialog#janelaBiblioteca QLabel#ajudaBiblioteca {
            color: #B9B9B9; font-size: 11px;
        }
        QDialog#janelaBiblioteca QFrame#cartaoBiblioteca {
            background: #202020; border: 1px solid #414141; border-radius: 9px;
        }
        QDialog#janelaBiblioteca QLabel#tituloCartao {
            color: #F6F6F6; font-size: 13px; font-weight: bold;
        }
        QDialog#janelaBiblioteca QComboBox {
            color: #F4F4F4; background: #151515;
            border: 1px solid #575757; border-radius: 7px; padding: 8px;
        }
        QDialog#janelaBiblioteca QPushButton {
            color: #F1F1F1; background: #303030;
            border: 1px solid #555555; border-radius: 7px;
            min-height: 24px; padding: 6px 10px;
        }
        QDialog#janelaBiblioteca QPushButton:hover { background: #444444; }
        QDialog#janelaBiblioteca QPushButton:disabled {
            color: #888888; background: #292929; border-color: #373737;
        }
        QDialog#janelaBiblioteca QPushButton#botaoPrimario {
            color: #131313; background: #E5E5E5; border-color: #E5E5E5;
            font-weight: bold;
        }
        QDialog#janelaBiblioteca QPushButton#botaoPrimario:hover { background: #FFFFFF; }
    )QSS");

    QVBoxLayout *layoutBiblioteca = new QVBoxLayout(dialogoBiblioteca);
    layoutBiblioteca->setContentsMargins(22, 20, 22, 16);
    layoutBiblioteca->setSpacing(12);
    QLabel *tituloBiblioteca = new QLabel("Meus presets", dialogoBiblioteca);
    tituloBiblioteca->setObjectName("tituloBiblioteca");
    QLabel *subtituloBiblioteca = new QLabel(
        "Salve, aplique e organize suas cadeias de filtros.", dialogoBiblioteca);
    subtituloBiblioteca->setObjectName("subtituloBiblioteca");
    subtituloBiblioteca->setWordWrap(true);
    layoutBiblioteca->addWidget(tituloBiblioteca);
    layoutBiblioteca->addWidget(subtituloBiblioteca);
    rotuloConta = new QLabel("", dialogoBiblioteca);
    rotuloConta->setObjectName("ajudaBiblioteca");
    rotuloConta->setWordWrap(true);
    layoutBiblioteca->addWidget(rotuloConta);

    QFrame *cartaoPresets = new QFrame(dialogoBiblioteca);
    cartaoPresets->setObjectName("cartaoBiblioteca");
    QVBoxLayout *layoutPresets = new QVBoxLayout(cartaoPresets);
    layoutPresets->setContentsMargins(14, 12, 14, 12);
    layoutPresets->setSpacing(9);
    QLabel *tituloPresets = new QLabel("CADEIAS SALVAS", cartaoPresets);
    tituloPresets->setObjectName("tituloCartao");
    rotuloAjudaPresets = new QLabel("Entre em sua conta para utilizar presets.", cartaoPresets);
    rotuloAjudaPresets->setObjectName("ajudaBiblioteca");
    rotuloAjudaPresets->setWordWrap(true);
    comboPresets = new QComboBox(cartaoPresets);
    comboPresets->setToolTip("Selecione uma cadeia de filtros salva em sua conta");
    comboPresets->setSizeAdjustPolicy(QComboBox::AdjustToMinimumContentsLengthWithIcon);
    comboPresets->setMinimumContentsLength(24);
    QHBoxLayout *acoesPreset = new QHBoxLayout();
    acoesPreset->setSpacing(8);
    botaoSalvarPreset = new QPushButton("Salvar cadeia atual", cartaoPresets);
    botaoCarregarPreset = new QPushButton("Aplicar preset", cartaoPresets);
    botaoCarregarPreset->setObjectName("botaoPrimario");
    botaoExcluirPreset = new QPushButton("Excluir", cartaoPresets);
    botaoExcluirPreset->setObjectName("botaoPerigo");
    acoesPreset->addWidget(botaoSalvarPreset, 2);
    acoesPreset->addWidget(botaoCarregarPreset, 2);
    acoesPreset->addWidget(botaoExcluirPreset, 1);
    layoutPresets->addWidget(tituloPresets);
    layoutPresets->addWidget(rotuloAjudaPresets);
    layoutPresets->addWidget(comboPresets);
    layoutPresets->addLayout(acoesPreset);
    layoutBiblioteca->addWidget(cartaoPresets);

    QLabel *notaBiblioteca = new QLabel(
        "Os presets armazenam os filtros e seus parâmetros, mas não o recorte.", dialogoBiblioteca);
    notaBiblioteca->setObjectName("ajudaBiblioteca");
    notaBiblioteca->setWordWrap(true);
    layoutBiblioteca->addWidget(notaBiblioteca);
    QDialogButtonBox *fecharBiblioteca = new QDialogButtonBox(QDialogButtonBox::Close, dialogoBiblioteca);
    layoutBiblioteca->addWidget(fecharBiblioteca);
    connect(fecharBiblioteca, &QDialogButtonBox::rejected,
            dialogoBiblioteca, &QDialog::reject);
    connect(botaoAbrirBiblioteca, &QPushButton::clicked, this, [this]() {
        if (!banco || ocupado) return;
        if (usuarioId <= 0)
            entrarOuCadastrar(); // apos entrar, a janela de presets abre automaticamente
        else
            dialogoBiblioteca->exec();
    });
    connect(botaoSair, &QPushButton::clicked, this, &InterfaceGrafica::sairDaConta);
    connect(botaoSalvarPreset, &QPushButton::clicked, this, &InterfaceGrafica::salvarPreset);
    connect(botaoCarregarPreset, &QPushButton::clicked, this, &InterfaceGrafica::carregarPreset);
    connect(botaoExcluirPreset, &QPushButton::clicked, this, &InterfaceGrafica::excluirPreset);
    connect(comboPresets, &QComboBox::currentIndexChanged, this,
            [this](int) { atualizarPainelPresets(); });

    layout->addWidget(grupoCadeia);

    // ----- 05. Processamento e saida juntos, no ponto natural do fluxo -----
    QGroupBox *grupoFinalizacao = new QGroupBox("05  ·  Processar e exportar", central);
    QVBoxLayout *layoutFinalizacao = new QVBoxLayout(grupoFinalizacao);
    layoutFinalizacao->setSpacing(6);
    botaoProcessar = new QPushButton("Processar áudio", grupoFinalizacao);
    botaoProcessar->setObjectName("botaoPrimario");
    // Recorte é uma ferramenta de edição do núcleo, não um FiltroAudio.
    // Fica fora da CadeiaFiltros e é aplicado ANTES dos filtros selecionados.
    QGroupBox *grupoCorte = new QGroupBox("Recortar trecho (opcional)", grupoFinalizacao);
    QVBoxLayout *layoutCorte = new QVBoxLayout(grupoCorte);
    caixaCorte = new QCheckBox("Ativar recorte de áudio", grupoCorte);
    caixaCorte->setObjectName("ativarRecorte");
    layoutCorte->addWidget(caixaCorte);
    // As duas alcas sobre a onda selecionam o trecho diretamente com o mouse.
    ondaCorte = new VisualizacaoOnda(QColor(229, 221, 121), grupoCorte);
    ondaCorte->setObjectName("ondaEditorCorte");
    ondaCorte->setFixedHeight(112);
    ondaCorte->setToolTip("Arraste as duas alças amarelas para marcar início e fim do trecho.");
    layoutCorte->addWidget(ondaCorte);
    modoCorte = new QComboBox(grupoCorte);
    modoCorte->setObjectName("modoRecorte");
    modoCorte->addItem("Manter somente o trecho selecionado");
    modoCorte->addItem("Remover o trecho selecionado");
    layoutCorte->addWidget(modoCorte);
    QHBoxLayout *linhaCorte = new QHBoxLayout();
    inicioCorte = new QDoubleSpinBox(grupoCorte);
    inicioCorte->setObjectName("inicioRecorte");
    inicioCorte->setDecimals(3);
    inicioCorte->setRange(0.0, 0.0);
    inicioCorte->setSingleStep(0.1);
    inicioCorte->setSuffix(" s");
    inicioCorte->setToolTip("Início do trecho a manter, em segundos.");
    fimCorte = new QDoubleSpinBox(grupoCorte);
    fimCorte->setObjectName("fimRecorte");
    fimCorte->setDecimals(3);
    fimCorte->setRange(0.0, 0.0);
    fimCorte->setSingleStep(0.1);
    fimCorte->setSuffix(" s");
    fimCorte->setToolTip("Fim do trecho a manter, em segundos.");
    corteAteOFim = new QCheckBox("Até o fim", grupoCorte);
    corteAteOFim->setObjectName("recorteAteOFim");
    corteAteOFim->setChecked(true);
    linhaCorte->addWidget(new QLabel("Início:", grupoCorte));
    linhaCorte->addWidget(inicioCorte, 1);
    linhaCorte->addWidget(new QLabel("Fim:", grupoCorte));
    linhaCorte->addWidget(fimCorte, 1);
    linhaCorte->addWidget(corteAteOFim);
    layoutCorte->addLayout(linhaCorte);
    QLabel *ajudaCorte = new QLabel(
        "Arraste as alças amarelas na onda. Escolha manter ou remover o intervalo "
        "destacado; o recorte ocorre antes dos filtros e também funciona sozinho.", grupoCorte);
    ajudaCorte->setObjectName("textoAjuda");
    ajudaCorte->setWordWrap(true);
    layoutCorte->addWidget(ajudaCorte);
    layoutFinalizacao->addWidget(grupoCorte);
    layoutFinalizacao->addWidget(botaoProcessar);
    QLabel *rotuloSaida = new QLabel("Destino do WAV processado:", grupoFinalizacao);
    layoutFinalizacao->addWidget(rotuloSaida);
    QHBoxLayout *linhaSaida = new QHBoxLayout();
    campoSaida = new QLineEdit(grupoFinalizacao);
    campoSaida->setPlaceholderText("Escolha o arquivo de saída .wav");
    QPushButton *botaoProcurarSaida = new QPushButton("Procurar...", grupoFinalizacao);
    botaoExportar = new QPushButton("Exportar WAV", grupoFinalizacao);
    botaoExportar->setObjectName("botaoPrimario");
    linhaSaida->addWidget(campoSaida, 1);
    linhaSaida->addWidget(botaoProcurarSaida);
    linhaSaida->addWidget(botaoExportar);
    layoutFinalizacao->addLayout(linhaSaida);
    layout->addWidget(grupoFinalizacao);

    // Visualizacao resumida da amplitude antes e depois dos filtros.
    QGroupBox *grupoOndas = new QGroupBox("06  ·  Ondas do áudio (amplitude)", central);
    QVBoxLayout *layoutOndas = new QVBoxLayout(grupoOndas);
    layoutOndas->setSpacing(5);
    layoutOndas->addWidget(new QLabel("Original", grupoOndas));
    ondaOriginal = new VisualizacaoOnda(QColor(229, 221, 121), grupoOndas);
    layoutOndas->addWidget(ondaOriginal);
    layoutOndas->addWidget(new QLabel("Processado", grupoOndas));
    ondaProcessada = new VisualizacaoOnda(QColor(229, 221, 121), grupoOndas);
    layoutOndas->addWidget(ondaProcessada);
    layout->addWidget(grupoOndas);

    // Comparação auditiva: sempre toca um único áudio por vez.
    QGroupBox *grupoReproducao = new QGroupBox("02  ·  Ouvir e comparar", central);
    QVBoxLayout *layoutReproducao = new QVBoxLayout(grupoReproducao);
    layoutReproducao->setSpacing(6);
    QHBoxLayout *linhaReproducao = new QHBoxLayout();
    botaoOuvirOriginal = new QPushButton("Ouvir original", grupoReproducao);
    botaoOuvirProcessado = new QPushButton("Ouvir processado", grupoReproducao);
    linhaReproducao->addWidget(botaoOuvirOriginal);
    linhaReproducao->addWidget(botaoOuvirProcessado);
    layoutReproducao->addLayout(linhaReproducao);

    QHBoxLayout *linhaControle = new QHBoxLayout();
    botaoPausarAudio = new QPushButton("Pausar áudio", grupoReproducao);
    botaoContinuarAudio = new QPushButton("Continuar áudio", grupoReproducao);
    botaoPararAudio = new QPushButton("Parar áudio", grupoReproducao);
    botaoPausarAudio->setIcon(style()->standardIcon(QStyle::SP_MediaPause));
    botaoContinuarAudio->setIcon(style()->standardIcon(QStyle::SP_MediaPlay));
    botaoPararAudio->setIcon(style()->standardIcon(QStyle::SP_MediaStop));
    linhaControle->addWidget(botaoPausarAudio);
    linhaControle->addWidget(botaoContinuarAudio);
    linhaControle->addWidget(botaoPararAudio);
    layoutReproducao->addLayout(linhaControle);
    QHBoxLayout *linhaProgresso = new QHBoxLayout();
    sliderProgresso = new QSlider(Qt::Horizontal, grupoReproducao);
    sliderProgresso->setRange(0, 0);
    sliderProgresso->setEnabled(false);
    sliderProgresso->setToolTip("Durante a reprodução, arraste para avançar ou voltar.");
    rotuloTempo = new QLabel("00:00 / 00:00", grupoReproducao);
    linhaProgresso->addWidget(sliderProgresso, 1);
    linhaProgresso->addWidget(rotuloTempo);
    layoutReproducao->addLayout(linhaProgresso);
    timerProgresso = new QTimer(this);
    timerProgresso->setInterval(200);
    connect(timerProgresso, &QTimer::timeout, this, &InterfaceGrafica::atualizarProgressoReproducao);
    QLabel *ajudaReproducao = new QLabel(
        "Carregue um WAV para ouvir o original. Processe-o para comparar o resultado.",
        grupoReproducao);
    ajudaReproducao->setWordWrap(true);
    layoutReproducao->addWidget(ajudaReproducao);
    // Ordem visual: 01 Entrada, 02 Reprodução, 03 Filtros, 04 Cadeia, 05 Saída, 06 Ondas.
    layout->insertWidget(1, grupoReproducao);

#if GUI_COM_AUDIO
    reprodutor = new ReprodutorAudio(this);
    reprodutor->aoAlterarEstado([this]() { atualizarEstado(); atualizarProgressoReproducao(); });
    connect(sliderProgresso, &QSlider::sliderReleased, this, [this]() {
        if (!reprodutor || !reprodutor->tocando()) return;
        QString erro;
        if (!reprodutor->buscarMs(sliderProgresso->value(), erro))
            QMessageBox::warning(this, "Reprodução", erro);
        atualizarProgressoReproducao();
    });
    timerProgresso->start();
    connect(botaoOuvirOriginal, &QPushButton::clicked, this, [this]() {
        QString erro;
        if (!reprodutor->tocarOriginal(erro))
            QMessageBox::warning(this, "Reprodução indisponível", erro);
        else
            statusBar()->showMessage("Reproduzindo áudio original.");
        atualizarEstado();
    });
    connect(botaoOuvirProcessado, &QPushButton::clicked, this, [this]() {
        QString erro;
        if (!audioResultado || !audioProcessado || !reprodutor->tocarProcessado(*audioResultado, erro))
            QMessageBox::warning(this, "Reprodução indisponível",
                                 erro.isEmpty() ? "Processe o áudio antes de reproduzi-lo." : erro);
        else
            statusBar()->showMessage("Reproduzindo áudio processado.");
        atualizarEstado();
    });
    connect(botaoPausarAudio, &QPushButton::clicked, this, [this]() {
        reprodutor->pausar();
        statusBar()->showMessage("Reprodução pausada.");
        atualizarEstado();
    });
    connect(botaoContinuarAudio, &QPushButton::clicked, this, [this]() {
        reprodutor->continuar();
        statusBar()->showMessage("Reprodução retomada.");
        atualizarEstado();
    });
    connect(botaoPararAudio, &QPushButton::clicked, this, [this]() {
        reprodutor->parar();
        statusBar()->showMessage("Reprodução interrompida.");
        atualizarEstado();
    });
#else
    grupoReproducao->setToolTip("Instale o módulo Qt Multimedia para habilitar a reprodução.");
    QLabel *avisoMultimedia = new QLabel(
        "Reprodução desativada: módulo Qt Multimedia não encontrado. "
        "Instale-o na mesma versão do Qt e configure o projeto novamente.", grupoReproducao);
    avisoMultimedia->setWordWrap(true);
    layoutReproducao->addWidget(avisoMultimedia);
#endif

    // ----- Ligações: arquivos -----
    connect(botaoProcurarEntrada, &QPushButton::clicked, this, &InterfaceGrafica::escolherEntrada);
    connect(botaoProcurarSaida,   &QPushButton::clicked, this, &InterfaceGrafica::escolherSaida);
    connect(botaoCarregar,        &QPushButton::clicked, this, &InterfaceGrafica::carregar);
    connect(botaoExportar,        &QPushButton::clicked, this, &InterfaceGrafica::exportar);
    connect(campoSaida, &QLineEdit::textEdited, this, [this](const QString &) {
        ultimaSaidaAutomatica.clear();
    });
    connect(new QShortcut(QKeySequence("Ctrl+O"), this), &QShortcut::activated,
            this, &InterfaceGrafica::escolherEntrada);
    connect(new QShortcut(QKeySequence("Ctrl+Return"), this), &QShortcut::activated,
            this, &InterfaceGrafica::aoProcessar);
    connect(new QShortcut(QKeySequence("Ctrl+Shift+S"), this), &QShortcut::activated,
            this, &InterfaceGrafica::exportar);

    // ----- Ligações: filtros -----
    connect(comboFiltros, &QComboBox::currentIndexChanged, this, &InterfaceGrafica::aoMudarFiltro);
    for (int i = 0; i < 2; ++i)
        connect(slider[i], &QSlider::valueChanged, this, [this, i](int) { atualizarValor(i); });

    // ----- Ligações: cadeia -----
    connect(botaoAdicionar, &QPushButton::clicked, this, &InterfaceGrafica::aoAdicionarFiltro);
    connect(botaoRemover,   &QPushButton::clicked, this, &InterfaceGrafica::aoRemoverFiltro);
    connect(botaoEditar,    &QPushButton::clicked, this, &InterfaceGrafica::aoEditarFiltro);
    connect(listaCadeia, &QListWidget::itemDoubleClicked, this,
            [this](QListWidgetItem *) { aoEditarFiltro(); });
    connect(botaoLimpar,    &QPushButton::clicked, this, &InterfaceGrafica::aoLimparCadeia);
    connect(botaoSubir,     &QPushButton::clicked, this, [this]() { moverFiltro(-1); });
    connect(botaoDescer,    &QPushButton::clicked, this, [this]() { moverFiltro(+1); });
    connect(listaCadeia, &QListWidget::currentRowChanged, this, [this](int) { atualizarBotoesCadeia(); });

    // ----- Ligações: processamento -----
    connect(botaoProcessar, &QPushButton::clicked, this, &InterfaceGrafica::aoProcessar);
    // Alterar o intervalo invalida apenas o resultado, sem descartar o WAV original.
    connect(caixaCorte, &QCheckBox::toggled, this, [this](bool) {
        invalidarAudioAposAlterarCadeia();
        atualizarEstado();
    });
    connect(modoCorte, &QComboBox::currentIndexChanged, this, [this](int) {
        invalidarAudioAposAlterarCadeia();
        atualizarEstado();
    });
    ondaCorte->aoMoverSelecao([this](double inicio, double fim) {
        const double duracao = fimCorte->maximum();
        if (duracao <= 0.0 || !arquivoCarregado) return;
        // Evita loops entre QDoubleSpinBox e o desenho arrastável.
        const QSignalBlocker bloquearInicio(inicioCorte);
        const QSignalBlocker bloquearFim(fimCorte);
        const QSignalBlocker bloquearAteOFim(corteAteOFim);
        inicioCorte->setValue(inicio * duracao);
        fimCorte->setValue(fim * duracao);
        corteAteOFim->setChecked(fim >= 0.999999);
        invalidarAudioAposAlterarCadeia();
        atualizarEstado();
    });
    connect(corteAteOFim, &QCheckBox::toggled, this, [this](bool) {
        invalidarAudioAposAlterarCadeia();
        atualizarEstado();
    });
    connect(inicioCorte, &QDoubleSpinBox::valueChanged, this, [this](double) {
        invalidarAudioAposAlterarCadeia();
        atualizarEstado();
    });
    connect(fimCorte, &QDoubleSpinBox::valueChanged, this, [this](double) {
        invalidarAudioAposAlterarCadeia();
        atualizarEstado();
    });
    connect(campoEntrada, &QLineEdit::textChanged, this, [this]() {
        // Caminho alterado: o audio anterior nao representa mais a entrada selecionada.
#if GUI_COM_AUDIO
        reprodutor->limpar();
#endif
        audioCarregado.reset();
        audioResultado.reset();
        arquivoCarregado = false;
        audioProcessado = false;
        ondaOriginal->limpar();
        ondaCorte->limpar();
        ondaProcessada->limpar();
        atualizarEstado();
        statusBar()->showMessage("Entrada alterada. Carregue o novo arquivo WAV.");
    });

    iniciarBanco();
    aoMudarFiltro(0);   // inicializa os sliders com o primeiro filtro
    atualizarBotoesCadeia();
    atualizarEstado();
    if (banco) statusBar()->showMessage("Pronto. Entre em uma conta para usar presets.");
}

// ---------- Arquivos ----------
void InterfaceGrafica::escolherEntrada() {
    QString caminho = QFileDialog::getOpenFileName(
        this, "Escolher arquivo de áudio", QString(), "Arquivos WAV (*.wav)");
    if (!caminho.isEmpty())
        campoEntrada->setText(caminho);
}

void InterfaceGrafica::escolherSaida() {
    QString caminho = QFileDialog::getSaveFileName(
        this, "Escolher arquivo de saída", QString(), "Arquivos WAV (*.wav)",
        nullptr, QFileDialog::DontConfirmOverwrite);   // a confirmação é feita em exportar()
    if (!caminho.isEmpty()) {
        ultimaSaidaAutomatica.clear();
        campoSaida->setText(caminho);
    }
}

void InterfaceGrafica::carregar() {
    QString caminho = limparCaminho(campoEntrada->text());

    // Antes de qualquer validacao, descarta o audio anterior.
#if GUI_COM_AUDIO
    reprodutor->limpar();
#endif
    // Assim, uma tentativa frustrada de carregamento nao deixa
    // um resultado antigo disponivel para processamento/exportacao.
    audioCarregado.reset();
    audioResultado.reset();
    caminhoCarregado.clear();
    arquivoCarregado = false;
    audioProcessado = false;
    ondaOriginal->limpar();
    ondaCorte->limpar();
    ondaProcessada->limpar();
    atualizarEstado();

    if (caminho.isEmpty()) {
        QMessageBox::warning(this, "Atenção", "Escolha um arquivo de entrada.");
        return;
    }

    QFileInfo info(caminho);
    if (!info.exists()) {
        QMessageBox::critical(this, "Erro", "O arquivo não foi encontrado:\n" + caminho);
        return;
    }
    if (!info.isFile()) {
        QMessageBox::critical(this, "Erro", "O caminho informado não é um arquivo:\n" + caminho);
        return;
    }
    if (!caminho.endsWith(".wav", Qt::CaseInsensitive)) {
        QMessageBox::warning(this, "Formato inválido", "O arquivo precisa ser .wav.");
        return;
    }

    try {
        auto novoAudio = GerenciadorArquivoWav::carregar(caminho.toStdString());
        if (!novoAudio) {
            QMessageBox::critical(this, "Erro ao carregar WAV",
                                  "O gerenciador não retornou um áudio válido.");
            return;
        }

#if GUI_COM_AUDIO
        // Guarda o som original antes que os filtros alterem as amostras em memória.
        reprodutor->definirOriginal(*novoAudio);
#endif
        audioCarregado = std::move(novoAudio);
        caminhoCarregado = caminho;
        // Novo arquivo: reinicia a seleção de recorte e usa a duração real do WAV.
        // Bloqueia sinais para não invalidar resultados enquanto atualiza o formulário.
        caixaCorte->blockSignals(true);
        inicioCorte->blockSignals(true);
        fimCorte->blockSignals(true);
        corteAteOFim->blockSignals(true);
        const auto canais = audioCarregado->get_num_canais();
        const auto taxa = audioCarregado->get_sample_rate();
        const double duracaoSegundos = (canais > 0 && taxa > 0)
            ? static_cast<double>(audioCarregado->get_num_amostras())
                / (static_cast<double>(canais) * taxa)
            : 0.0;
        caixaCorte->setChecked(false);
        inicioCorte->setRange(0.0, duracaoSegundos);
        fimCorte->setRange(0.0, duracaoSegundos);
        inicioCorte->setValue(0.0);
        fimCorte->setValue(duracaoSegundos);
        corteAteOFim->setChecked(true);
        caixaCorte->blockSignals(false);
        inicioCorte->blockSignals(false);
        fimCorte->blockSignals(false);
        corteAteOFim->blockSignals(false);
        ondaOriginal->definirAudio(*audioCarregado);
        ondaCorte->definirAudio(*audioCarregado);
        const QFileInfo entrada(caminho);
        if (campoSaida->text().trimmed().isEmpty() ||
            campoSaida->text() == ultimaSaidaAutomatica) {
            ultimaSaidaAutomatica = entrada.dir().filePath(entrada.completeBaseName() + "_processado.wav");
            campoSaida->setText(ultimaSaidaAutomatica);
        }
        registrarArquivoRecente(caminho);
        ondaProcessada->limpar();
        audioProcessado = false;
        arquivoCarregado = true;
        atualizarEstado();
        statusBar()->showMessage("Arquivo carregado: " + caminho);
    } catch (const std::exception &erro) {
        QMessageBox::critical(this, "Erro ao carregar WAV",
                              QString::fromUtf8(erro.what()));
    } catch (...) {
        QMessageBox::critical(this, "Erro ao carregar WAV",
                              "Ocorreu um erro inesperado durante o carregamento.");
    }
}

void InterfaceGrafica::exportar() {
    if (!audioResultado || !audioProcessado) {
        QMessageBox::warning(this, "Atenção",
                             "Carregue e processe um arquivo WAV antes de exportar.");
        return;
    }

    QString caminho = limparCaminho(campoSaida->text());

    if (caminho.isEmpty()) {
        QMessageBox::warning(this, "Atenção", "Escolha o arquivo de saída.");
        return;
    }
    if (!caminho.endsWith(".wav", Qt::CaseInsensitive))
        caminho += ".wav";
    campoSaida->setText(caminho);   // mostra ao usuário o nome final

    QFileInfo info(caminho);
    if (info.isDir()) {
        QMessageBox::critical(this, "Erro", "O caminho informado é uma pasta:\n" + caminho);
        return;
    }
    if (!info.dir().exists()) {
        QMessageBox::critical(this, "Erro",
            "A pasta de destino não existe:\n" + info.absolutePath());
        return;
    }

    // Saída igual à entrada = sobrescrever o original
    QString entrada = caminhoCarregado;   // arquivo carregado, nao o texto atual do campo
    bool mesmoArquivo = info.exists() && QFileInfo::exists(entrada)
        && QFileInfo(entrada).canonicalFilePath() == info.canonicalFilePath();

    if (mesmoArquivo || info.exists()) {
        QString texto = mesmoArquivo
            ? "O arquivo de saída é o mesmo arquivo de entrada.\n"
              "Continuar vai substituir o original pela versão processada."
            : "O arquivo já existe. Deseja sobrescrever?\n" + caminho;
        auto resposta = QMessageBox::question(
            this, "Sobrescrever?", texto,
            QMessageBox::Yes | QMessageBox::No, QMessageBox::No);   // padrão: Não
        if (resposta != QMessageBox::Yes)
            return;
    }

    try {
        // So autoriza sobrescrever quando o usuario confirmou na caixa de dialogo.
        GerenciadorArquivoWav::exportar(caminho.toStdString(), *audioResultado, info.exists());
        statusBar()->showMessage("Exportado para: " + caminho);
    } catch (const std::exception &erro) {
        QMessageBox::critical(this, "Erro ao exportar WAV",
                              QString::fromUtf8(erro.what()));
    } catch (...) {
        QMessageBox::critical(this, "Erro ao exportar WAV",
                              "Ocorreu um erro inesperado durante a exportação.");
    }
}

// ---------- Filtros ----------
void InterfaceGrafica::aoMudarFiltro(int indice) {
    if (indice < 0 || indice >= catalogoFiltros().size()) {
        botaoAdicionar->setEnabled(false);
        return;
    }
    const FiltroDef &f = catalogoFiltros()[indice];
    const bool disponivel = filtroDisponivel(f.tipo);
    botaoAdicionar->setEnabled(disponivel);
    botaoAdicionar->setToolTip(disponivel ? QString() :
        "Filtro ainda nao implementado pelo nucleo. Nao pode ser adicionado.");

    for (int i = 0; i < 2; ++i) {
        bool usado = i < f.parametros.size();
        rotuloParam[i]->setVisible(usado);
        slider[i]->setVisible(usado);
        valorParam[i]->setVisible(usado);

        if (usado) {
            const ParametroDef &p = f.parametros[i];
            rotuloParam[i]->setText(p.nome + ":");
            slider[i]->blockSignals(true);   // evita disparar valueChanged durante a configuração
            slider[i]->setRange(p.min, p.max);
            slider[i]->setValue(p.padrao);
            slider[i]->blockSignals(false);
            atualizarValor(i);
        }
    }
}

void InterfaceGrafica::atualizarValor(int i) {
    int indice = comboFiltros->currentIndex();
    if (indice < 0) return;
    const FiltroDef &f = catalogoFiltros()[indice];
    if (i >= f.parametros.size()) return;
    valorParam[i]->setText(QString::number(slider[i]->value()) + f.parametros[i].unidade);
}

// ---------- Cadeia de filtros ----------
void InterfaceGrafica::aoAdicionarFiltro() {
    int indice = comboFiltros->currentIndex();
    if (indice < 0 || indice >= catalogoFiltros().size()) return;
    const FiltroDef &f = catalogoFiltros()[indice];
    if (!filtroDisponivel(f.tipo)) {
        QMessageBox::information(this, "Filtro indisponivel",
                                 "Este filtro ainda nao esta implementado no nucleo.");
        return;
    }
    if ((f.tipo == TipoFiltro::GanhoPorCanal ||
         f.tipo == TipoFiltro::EstereoParaMono) && audioCarregado &&
        audioCarregado->get_num_canais() != 2) {
        QMessageBox::information(this, "Áudio incompatível",
            "Este filtro requer um WAV estéreo (2 canais).");
        return;
    }

    if (listaCadeia->count() >= LIMITE_FILTROS_CADEIA) {
        QMessageBox::warning(this, "Limite da cadeia",
            QString("A cadeia aceita no máximo %1 filtros.").arg(LIMITE_FILTROS_CADEIA));
        return;
    }

    // Guarda no item: [índice do filtro no catálogo, valor1, valor2...]
    // (é daqui que a CadeiaFiltros real será montada depois)
    QVariantList dados;
    dados << indice;
    for (int i = 0; i < f.parametros.size(); ++i)
        dados << slider[i]->value();

    QListWidgetItem *item = new QListWidgetItem(descricaoDoFiltro(f, dados), listaCadeia);
    item->setData(Qt::UserRole, dados);
    listaCadeia->setCurrentItem(item);

    const bool recarregar = invalidarAudioAposAlterarCadeia();
    atualizarBotoesCadeia();
    atualizarEstado();
    if (recarregar)
        statusBar()->showMessage("Cadeia alterada. Você já pode processar novamente.");
    else if (filtroDisponivel(f.tipo))
        statusBar()->showMessage(QString("Filtro adicionado. Cadeia com %1 filtro(s).").arg(listaCadeia->count()));
    else
        statusBar()->showMessage("Filtro adicionado, mas ele ainda não existe no núcleo e será ignorado ao processar.");
}

// Edita um filtro ja adicionado, sem alterar os outros itens da cadeia.
void InterfaceGrafica::aoEditarFiltro() {
    QListWidgetItem *item = listaCadeia->currentItem();
    if (!item) return;

    const QVariantList dados = item->data(Qt::UserRole).toList();
    const int indice = dados.isEmpty() ? -1 : dados[0].toInt();
    if (indice < 0 || indice >= catalogoFiltros().size()) {
        QMessageBox::warning(this, "Filtro invalido", "O item selecionado e invalido.");
        return;
    }

    const FiltroDef &f = catalogoFiltros()[indice];
    if (!filtroDisponivel(f.tipo) || f.parametros.isEmpty()) return;

    QDialog dialog(this);
    dialog.setWindowTitle("Editar parametros - " + f.nome);
    QFormLayout formulario(&dialog);
    QVector<QSpinBox *> entradas;
    for (int i = 0; i < f.parametros.size(); ++i) {
        const ParametroDef &p = f.parametros[i];
        auto *controle = new QSpinBox(&dialog);
        controle->setRange(p.min, p.max);
        controle->setSuffix(p.unidade);
        controle->setValue(i + 1 < dados.size() ? dados[i + 1].toInt() : p.padrao);
        formulario.addRow(p.nome + ":", controle);
        entradas << controle;
    }

    QDialogButtonBox acoes(QDialogButtonBox::Ok | QDialogButtonBox::Cancel, &dialog);
    formulario.addRow(&acoes);
    connect(&acoes, &QDialogButtonBox::accepted, &dialog, &QDialog::accept);
    connect(&acoes, &QDialogButtonBox::rejected, &dialog, &QDialog::reject);
    if (dialog.exec() != QDialog::Accepted) return;

    QVariantList novosDados;
    novosDados << indice;
    for (QSpinBox *controle : entradas)
        novosDados << controle->value();
    if (novosDados == dados) return;

    item->setData(Qt::UserRole, novosDados);
    item->setText(descricaoDoFiltro(f, novosDados));
    const bool recarregar = invalidarAudioAposAlterarCadeia();
    atualizarEstado();
    statusBar()->showMessage(recarregar
        ? "Parâmetros alterados. Você já pode processar novamente."
        : "Parametros do filtro atualizados.");
}

void InterfaceGrafica::aoRemoverFiltro() {
    int linha = listaCadeia->currentRow();
    if (linha < 0) return;

    delete listaCadeia->takeItem(linha);   // takeItem tira da lista e passa a posse; o delete libera
    if (listaCadeia->count() > 0)
        listaCadeia->setCurrentRow(qMin(linha, listaCadeia->count() - 1));

    const bool recarregar = invalidarAudioAposAlterarCadeia();
    atualizarBotoesCadeia();
    atualizarEstado();
    statusBar()->showMessage(recarregar
        ? "Cadeia alterada. Você já pode processar novamente."
        : "Filtro removido.");
}

void InterfaceGrafica::aoLimparCadeia() {
    if (listaCadeia->count() == 0) return;

    auto resposta = QMessageBox::question(
        this, "Limpar cadeia", "Remover todos os filtros da cadeia?",
        QMessageBox::Yes | QMessageBox::No, QMessageBox::No);
    if (resposta != QMessageBox::Yes)
        return;

    listaCadeia->clear();
    const bool recarregar = invalidarAudioAposAlterarCadeia();
    atualizarBotoesCadeia();
    atualizarEstado();
    statusBar()->showMessage(recarregar
        ? "Cadeia alterada. Você já pode processar novamente."
        : "Cadeia limpa.");
}

void InterfaceGrafica::moverFiltro(int delta) {
    int linha = listaCadeia->currentRow();
    int destino = linha + delta;
    if (linha < 0 || destino < 0 || destino >= listaCadeia->count())
        return;

    QListWidgetItem *item = listaCadeia->takeItem(linha);
    listaCadeia->insertItem(destino, item);
    listaCadeia->setCurrentRow(destino);
    const bool recarregar = invalidarAudioAposAlterarCadeia();
    atualizarBotoesCadeia();
    atualizarEstado();
    if (recarregar)
        statusBar()->showMessage("Ordem alterada. Você já pode processar novamente.");
}

// Uma mudança na cadeia invalida o último resultado, preservando o original.
bool InterfaceGrafica::invalidarAudioAposAlterarCadeia() {
    if (!audioProcessado)
        return false;

#if GUI_COM_AUDIO
    reprodutor->parar();
#endif
    audioResultado.reset();
    audioProcessado = false;
    ondaProcessada->limpar();
    return true;
}

void InterfaceGrafica::atualizarBotoesCadeia() {
    atualizarPainelPresets();
    int linha = listaCadeia->currentRow();
    int total = listaCadeia->count();
    botaoSubir->setEnabled(linha > 0);
    botaoDescer->setEnabled(linha >= 0 && linha < total - 1);
    botaoRemover->setEnabled(linha >= 0);
    botaoLimpar->setEnabled(total > 0);

    bool podeEditar = false;
    if (linha >= 0) {
        const QVariantList dados = listaCadeia->item(linha)->data(Qt::UserRole).toList();
        const int indice = dados.isEmpty() ? -1 : dados[0].toInt();
        if (indice >= 0 && indice < catalogoFiltros().size()) {
            const FiltroDef &f = catalogoFiltros()[indice];
            podeEditar = filtroDisponivel(f.tipo) && !f.parametros.isEmpty();
        }
    }
    botaoEditar->setEnabled(podeEditar);
}

// ---------- Banco SQLite / perfis e presets ----------
void InterfaceGrafica::iniciarBanco() {
    // O banco fica na pasta de dados do usuario (nao no diretorio de build).
    const QString pasta = QStandardPaths::writableLocation(QStandardPaths::AppDataLocation);
    if (pasta.isEmpty() || !QDir().mkpath(pasta)) {
        rotuloConta->setText("Banco indisponível: pasta de dados inacessível.");
        atualizarPainelPresets();
        return;
    }
    try {
        banco = std::make_unique<GerenciadorBancoDados>(
            QDir(pasta).filePath("na_escuta.sqlite3").toUtf8().toStdString());
        atualizarListaPresets();
    } catch (const std::exception &erro) {
        rotuloConta->setText("Banco indisponível: " + QString::fromUtf8(erro.what()));
        atualizarPainelPresets();
        statusBar()->showMessage("Banco de dados indisponível; as demais funções continuam disponíveis.");
    }
}

void InterfaceGrafica::atualizarPainelPresets() {
    const bool conectado = banco && usuarioId > 0;
    botaoAbrirBiblioteca->setEnabled(!ocupado && banco);
    botaoAbrirBiblioteca->setText(conectado ? "Meus presets" : "Entrar / Cadastrar");
    botaoAbrirBiblioteca->setToolTip(conectado
        ? "Abrir seus presets salvos" : "Entre ou crie uma conta para acessar seus presets");
    botaoSair->setVisible(conectado);
    botaoSair->setEnabled(!ocupado && conectado);
    comboPresets->setEnabled(!ocupado && conectado && comboPresets->count() > 0);
    botaoSalvarPreset->setEnabled(!ocupado && conectado && listaCadeia->count() > 0);
    const bool escolhido = conectado && comboPresets->currentIndex() >= 0;
    botaoCarregarPreset->setEnabled(!ocupado && escolhido);
    botaoExcluirPreset->setEnabled(!ocupado && escolhido);
    const QString contaCabecalho = !banco ? "Banco indisponível" :
                                  conectado ? nomeUsuario : "Visitante";
    rotuloContaCabecalho->setText(
        rotuloContaCabecalho->fontMetrics().elidedText(contaCabecalho, Qt::ElideRight, 165));
    rotuloContaCabecalho->setToolTip(contaCabecalho);
    if (banco)
        rotuloConta->setText(conectado ? "Conectado como: " + nomeUsuario : "Nenhuma conta conectada");
    if (!banco)
        rotuloAjudaPresets->setText("O banco de dados não está disponível neste momento.");
    else if (!conectado)
        rotuloAjudaPresets->setText("Entre em sua conta para salvar e reutilizar cadeias de filtros.");
    else if (comboPresets->count() == 0)
        rotuloAjudaPresets->setText("Ainda não há presets salvos. Monte uma cadeia de filtros e salve-a aqui.");
    else
        rotuloAjudaPresets->setText("Selecione um preset salvo para aplicar seus filtros à cadeia atual.");
}

void InterfaceGrafica::atualizarListaPresets() {
    comboPresets->clear();
    if (!banco || usuarioId <= 0) {
        atualizarPainelPresets();
        return;
    }
    uint32_t quantidade = 0;
    auto nomes = banco->listar_presets(usuarioId, quantidade);
    for (uint32_t i = 0; i < quantidade; ++i)
        comboPresets->addItem(QString::fromUtf8(nomes[i].c_str()));
    atualizarPainelPresets();
}

void InterfaceGrafica::entrarOuCadastrar() {
    if (!banco || ocupado) return;
    QDialog dialog(this);
    dialog.setWindowTitle("Entrar ou criar conta · Na Escuta?");
    dialog.setMinimumWidth(420);
    dialog.setStyleSheet(R"QSS(
        QDialog { color: #F3F3F3; background-color: #161616; }
        QLabel { color: #ECECEC; }
        QLabel#tituloAcesso { font-size: 17px; font-weight: bold; color: #FFFFFF; }
        QLabel#descricaoAcesso { color: #B7B7B7; font-size: 11px; }
        QLineEdit {
            background: #101010; color: #F3F3F3;
            border: 1px solid #555555; border-radius: 7px;
            padding: 8px;
        }
        QLineEdit:focus { border-color: #D0D0D0; }
        QPushButton {
            color: #F0F0F0; background: #303030;
            border: 1px solid #555555; border-radius: 7px;
            min-height: 25px; padding: 6px 10px;
        }
        QPushButton:hover { background: #444444; }
        QPushButton#botaoPrimario { color: #131313; background: #E5E5E5; font-weight: bold; }
    )QSS");
    QFormLayout formulario(&dialog);
    formulario.setContentsMargins(18, 18, 18, 18);
    formulario.setSpacing(11);
    QLabel tituloAcesso("Entrar ou criar conta", &dialog);
    tituloAcesso.setObjectName("tituloAcesso");
    QLabel descricaoAcesso("Entre com uma conta de teste ou crie uma nova.", &dialog);
    descricaoAcesso.setObjectName("descricaoAcesso");
    descricaoAcesso.setWordWrap(true);
    formulario.addRow(&tituloAcesso);
    formulario.addRow(&descricaoAcesso);
    QLineEdit usuario(&dialog);
    QLineEdit senha(&dialog);
    usuario.setPlaceholderText("Nome de usuário");
    senha.setPlaceholderText("Senha");
    senha.setEchoMode(QLineEdit::Password);
    usuario.setMaxLength(50);
    senha.setMaxLength(50);
    formulario.addRow("Usuário:", &usuario);
    formulario.addRow("Senha:", &senha);
    QLabel aviso("Uso acadêmico: não utilize senhas pessoais neste aplicativo.", &dialog);
    aviso.setWordWrap(true);
    formulario.addRow(&aviso);
    QDialogButtonBox botoes(&dialog);
    QPushButton *entrar = botoes.addButton("Entrar", QDialogButtonBox::ActionRole);
    entrar->setObjectName("botaoPrimario");
    QPushButton *cadastrar = botoes.addButton("Criar conta", QDialogButtonBox::ActionRole);
    botoes.addButton(QDialogButtonBox::Cancel);
    formulario.addRow(&botoes);
    connect(&botoes, &QDialogButtonBox::rejected, &dialog, &QDialog::reject);
    auto executar = [&](bool criar) {
        const QString nome = usuario.text().trimmed();
        if (nome.isEmpty() || senha.text().isEmpty() ||
            nome.toUtf8().size() > 50 || senha.text().toUtf8().size() > 50) {
            QMessageBox::warning(&dialog, "Dados inválidos", "Usuário e senha devem ter de 1 a 50 bytes.");
            return;
        }
        try {
            const std::string n = nome.toUtf8().toStdString();
            const std::string p = senha.text().toUtf8().toStdString();
            const int64_t id = criar ? banco->cadastrar_usuario(n, p) : banco->autenticar(n, p);
            usuarioId = id;
            nomeUsuario = nome;
            dialog.accept();
        } catch (const std::exception &erro) {
            QMessageBox::warning(&dialog, criar ? "Falha no cadastro" : "Falha no login",
                                 QString::fromUtf8(erro.what()));
        }
    };
    connect(entrar, &QPushButton::clicked, &dialog, [&]() { executar(false); });
    connect(cadastrar, &QPushButton::clicked, &dialog, [&]() { executar(true); });
    const bool autenticado = dialog.exec() == QDialog::Accepted;
    if (autenticado) {
        try {
            atualizarListaPresets();
            statusBar()->showMessage("Conta conectada: " + nomeUsuario);
        } catch (const std::exception &erro) {
            QMessageBox::warning(this, "Presets", QString::fromUtf8(erro.what()));
        }
    }
    atualizarPainelPresets();
    if (autenticado)
        dialogoBiblioteca->exec(); // exibe presets somente depois do login/cadastro
}

void InterfaceGrafica::sairDaConta() {
    usuarioId = 0;
    nomeUsuario.clear();
    comboPresets->clear();
    atualizarPainelPresets();
    statusBar()->showMessage("Conta desconectada.");
}

void InterfaceGrafica::salvarPreset() {
    if (!banco || usuarioId <= 0 || listaCadeia->count() == 0 || ocupado) return;
    bool confirmado = false;
    QString nome = QInputDialog::getText(dialogoBiblioteca, "Salvar preset", "Nome do preset:",
        QLineEdit::Normal, comboPresets->currentText(), &confirmado).trimmed();
    if (!confirmado) return;
    if (nome.isEmpty() || nome.toUtf8().size() > 50) {
        QMessageBox::warning(dialogoBiblioteca, "Nome inválido", "O nome do preset deve ter de 1 a 50 bytes.");
        return;
    }
    QList<QVariantList> itens;
    for (int i = 0; i < listaCadeia->count(); ++i)
        itens << listaCadeia->item(i)->data(Qt::UserRole).toList();
    try {
        auto montada = montarCadeia(itens);
        if (!montada.erro.isEmpty() || !montada.ignorados.isEmpty() || !montada.cadeia ||
            montada.cadeia->get_quantidade() != static_cast<uint32_t>(itens.size())) {
            QMessageBox::warning(dialogoBiblioteca, "Cadeia inválida", "Não foi possível preparar todos os filtros para salvar.");
            return;
        }
        const std::string titulo = nome.toUtf8().toStdString();
        if (banco->existe_preset(usuarioId, titulo) && QMessageBox::question(
            this, "Substituir preset?", "Já existe um preset com esse nome. Substituir?",
            QMessageBox::Yes | QMessageBox::No, QMessageBox::No) != QMessageBox::Yes) return;
        banco->salvar_preset(usuarioId, titulo, *montada.cadeia);
        atualizarListaPresets();
        comboPresets->setCurrentText(nome);
        statusBar()->showMessage("Preset salvo no banco: " + nome);
    } catch (const std::exception &erro) {
        QMessageBox::critical(dialogoBiblioteca, "Erro ao salvar preset", QString::fromUtf8(erro.what()));
    }
}

/// Só altera a lista se o preset inteiro for válido.
void InterfaceGrafica::carregarPreset() {
    if (!banco || usuarioId <= 0 || comboPresets->currentIndex() < 0 || ocupado) return;
    const QString nome = comboPresets->currentText();
    try {
        auto cadeia = banco->carregar_preset(usuarioId, nome.toUtf8().toStdString());
        if (!cadeia || cadeia->get_quantidade() > LIMITE_FILTROS_CADEIA)
            throw std::invalid_argument("Preset ultrapassa o limite da cadeia.");
        QList<QVariantList> itens;
        QStringList descricoes;
        // Prepara tudo ANTES de modificar a lista: falhas nao destroem a cadeia atual.
        for (uint32_t i = 0; i < cadeia->get_quantidade(); ++i) {
            const FiltroAudio *filtro = cadeia->get_filtro(i);
            if (!filtro) throw std::invalid_argument("Preset tem filtro inválido.");
            const auto v = PresetConversaoGui::converter(*filtro);
            const QString tipo = QString::fromStdString(v.tipo);
            int indice = -1;
            for (int j = 0; j < catalogoFiltros().size(); ++j) {
                const TipoFiltro t = catalogoFiltros()[j].tipo;
                const bool corresponde =
                    (tipo == "Volume" && t == TipoFiltro::Volume) ||
                    (tipo == "Distorcao" && t == TipoFiltro::Distorcao) ||
                    (tipo == "Eco" && t == TipoFiltro::Eco) ||
                    (tipo == "GanhoCanal" && t == TipoFiltro::GanhoPorCanal) ||
                    (tipo == "RealceFrequencia" && t == TipoFiltro::ReforcoFrequencia) ||
                    (tipo == "LimpaRuido" && t == TipoFiltro::LimpezaFala) ||
                    (tipo == "Normalizador" && t == TipoFiltro::NormalizacaoVolume) ||
                    (tipo == "EstereoMono" && t == TipoFiltro::EstereoParaMono);
                if (corresponde) { indice = j; break; }
            }
            if (indice < 0) throw std::invalid_argument("Filtro nao encontrado no catalogo: " + v.tipo);
            const auto &def = catalogoFiltros()[indice];
            if (v.parametros.size() != static_cast<size_t>(def.parametros.size()))
                throw std::invalid_argument("Quantidade de parametros incompativel com a GUI.");
            QVariantList item;
            item << indice;
            for (int p = 0; p < def.parametros.size(); ++p) {
                const int valor = v.parametros[static_cast<size_t>(p)];
                if (valor < def.parametros[p].min || valor > def.parametros[p].max)
                    throw std::invalid_argument("Parametro do preset fora da faixa da interface.");
                item << valor;
            }
            itens << item;
            descricoes << descricaoDoFiltro(def, item);
        }
        if (listaCadeia->count() > 0 && QMessageBox::question(dialogoBiblioteca, "Carregar preset",
            "Substituir a cadeia atual pelo preset selecionado?",
            QMessageBox::Yes | QMessageBox::No, QMessageBox::No) != QMessageBox::Yes) return;
        listaCadeia->clear();
        for (int i = 0; i < itens.size(); ++i) {
            auto *item = new QListWidgetItem(descricoes[i], listaCadeia);
            item->setData(Qt::UserRole, itens[i]);
        }
        if (listaCadeia->count() > 0) listaCadeia->setCurrentRow(0);
        invalidarAudioAposAlterarCadeia();
        atualizarBotoesCadeia();
        atualizarEstado();
        statusBar()->showMessage("Preset carregado: " + nome);
        dialogoBiblioteca->accept(); // mostra imediatamente a cadeia restaurada
    } catch (const std::exception &erro) {
        QMessageBox::warning(dialogoBiblioteca, "Erro ao carregar preset",
            QString::fromUtf8(erro.what()) +
            "\nA cadeia atual foi preservada. Se o preset usar parâmetros decimais, "
            "a interface não pode representá-los sem perda.");
    }
}

void InterfaceGrafica::excluirPreset() {
    if (!banco || usuarioId <= 0 || comboPresets->currentIndex() < 0 || ocupado) return;
    const QString nome = comboPresets->currentText();
    if (QMessageBox::question(dialogoBiblioteca, "Excluir preset",
        "Excluir definitivamente o preset '" + nome + "'?",
        QMessageBox::Yes | QMessageBox::No, QMessageBox::No) != QMessageBox::Yes) return;
    try {
        banco->excluir_preset(usuarioId, nome.toUtf8().toStdString());
        atualizarListaPresets();
        statusBar()->showMessage("Preset excluído: " + nome);
    } catch (const std::exception &erro) {
        QMessageBox::critical(dialogoBiblioteca, "Erro ao excluir preset", QString::fromUtf8(erro.what()));
    }
}

// ---------- Processamento ----------
// O formulario e as alcas mostram o mesmo intervalo em segundos/frações.
void InterfaceGrafica::sincronizarOndaCorte() {
    const double duracao = fimCorte->maximum();
    if (duracao > 0.0) {
        const double fim = corteAteOFim->isChecked() ? duracao : fimCorte->value();
        ondaCorte->definirSelecao(inicioCorte->value() / duracao, fim / duracao);
    } else {
        ondaCorte->definirSelecao(0.0, 1.0);
    }
}

// Processar requer um WAV e pelo menos uma operação: filtro OU recorte.
void InterfaceGrafica::atualizarControlesCorte() {
    const bool disponivel = !ocupado && arquivoCarregado && audioCarregado;
    caixaCorte->setEnabled(disponivel);
    const bool ativo = disponivel && caixaCorte->isChecked();
    inicioCorte->setEnabled(ativo);
    corteAteOFim->setEnabled(ativo);
    fimCorte->setEnabled(ativo && !corteAteOFim->isChecked());
    modoCorte->setEnabled(ativo);
    ondaCorte->habilitarSelecao(ativo);
    sincronizarOndaCorte();
}

void InterfaceGrafica::atualizarEstado() {
    const bool temCadeia = listaCadeia->count() > 0;
    const bool temCorte = caixaCorte->isChecked();
    botaoProcessar->setEnabled(!ocupado && arquivoCarregado && audioCarregado &&
                               (temCadeia || temCorte));
    atualizarControlesCorte();
    atualizarPainelPresets();
    botaoExportar->setEnabled(!ocupado && audioResultado && audioProcessado);
#if GUI_COM_AUDIO
    botaoOuvirOriginal->setEnabled(reprodutor && reprodutor->temOriginal());
    botaoOuvirProcessado->setEnabled(audioResultado && audioProcessado);
    botaoPausarAudio->setEnabled(reprodutor && reprodutor->reproduzindo());
    botaoContinuarAudio->setEnabled(reprodutor && reprodutor->pausado());
    botaoPararAudio->setEnabled(reprodutor && reprodutor->tocando());
    sliderProgresso->setEnabled(reprodutor && reprodutor->tocando());
#else
    botaoOuvirOriginal->setEnabled(false);
    botaoOuvirProcessado->setEnabled(false);
    botaoPausarAudio->setEnabled(false);
    botaoContinuarAudio->setEnabled(false);
    botaoPararAudio->setEnabled(false);
    sliderProgresso->setEnabled(false);
#endif
    botaoExportar->setToolTip(audioProcessado
        ? QString() : "Processe um arquivo WAV antes de exportar.");

    if (!arquivoCarregado || !audioCarregado) {
        rotuloInfoAudio->setText("Nenhum arquivo WAV carregado.");
        rotuloEstadoAudio->setText("Estado: aguardando carregamento.");
    } else {
        const uint16_t canais = audioCarregado->get_num_canais();
        const uint32_t frequencia = audioCarregado->get_sample_rate();
        const uint16_t bits = audioCarregado->get_bits_per_sample();
        const uint32_t amostras = audioCarregado->get_num_amostras();

        QString duracao = "indisponível";
        if (canais > 0 && frequencia > 0) {
            const double segundos = static_cast<double>(amostras)
                / (static_cast<double>(canais) * frequencia);
            duracao = QString::number(segundos, 'f', 2) + " s";
        }

        rotuloInfoAudio->setText(
            QString("Canais: %1  |  Taxa: %2 Hz  |  Resolução: %3 bits  |  "
                    "Amostras: %4  |  Duração: %5")
                .arg(canais).arg(frequencia).arg(bits).arg(amostras).arg(duracao));
        rotuloEstadoAudio->setText(ocupado ? "Estado: processando áudio..." : audioProcessado
            ? "Estado: áudio processado; pronto para exportar ou reprocessar."
            : "Estado: WAV carregado; aguardando processamento.");
    }

    if (!arquivoCarregado || !audioCarregado)
        botaoProcessar->setToolTip("Carregue um arquivo .wav primeiro.");
    else if (!temCadeia && !temCorte)
        botaoProcessar->setToolTip("Adicione um filtro ou ative o recorte.");
    else
        botaoProcessar->setToolTip("");
}

// Trava a tela inteira enquanto o processamento roda (evita cliques no meio dele).
void InterfaceGrafica::definirOcupado(bool ocupado) {
    this->ocupado = ocupado;
    centralWidget()->setEnabled(!ocupado);
    atualizarEstado();
}

/// Relê o arquivo e processa, sem alterar o original.
void InterfaceGrafica::aoProcessar() {
    if (ocupado) return;
    const int quantidade = listaCadeia->count();
    const bool recortar = caixaCorte->isChecked();
    if (!arquivoCarregado || !audioCarregado || (quantidade == 0 && !recortar)) {
        QMessageBox::warning(this, "Atenção",
            "Carregue um WAV e adicione um filtro ou ative o recorte.");
        return;
    }
    // Validação de parâmetros da GUI. O núcleo mantém sua própria validação.
    if (recortar) {
        const auto canais = audioCarregado->get_num_canais();
        const auto taxa = audioCarregado->get_sample_rate();
        const double duracaoMs = (canais > 0 && taxa > 0)
            ? 1000.0 * static_cast<double>(audioCarregado->get_num_amostras())
                / (static_cast<double>(canais) * taxa)
            : 0.0;
        const double inicioMs = inicioCorte->value() * 1000.0;
        const double fimMs = fimCorte->value() * 1000.0;
        if (inicioMs >= duracaoMs || (!corteAteOFim->isChecked() && fimMs <= inicioMs)) {
            QMessageBox::warning(this, "Intervalo inválido",
                "Escolha um início anterior à duração do áudio e um fim maior que o início.");
            return;
        }
        if (modoCorte->currentIndex() == 1 && inicioMs <= 0.0 &&
            (corteAteOFim->isChecked() || fimMs >= duracaoMs)) {
            QMessageBox::warning(this, "Intervalo inválido",
                "Não é possível remover todo o áudio. Arraste uma das alças para preservar algum trecho.");
            return;
        }
    }

    for (int i = 0; i < quantidade; ++i) {
        const QVariantList dados = listaCadeia->item(i)->data(Qt::UserRole).toList();
        const int indice = dados.isEmpty() ? -1 : dados[0].toInt();
        if (indice >= 0 && indice < catalogoFiltros().size() &&
            (catalogoFiltros()[indice].tipo == TipoFiltro::GanhoPorCanal ||
             catalogoFiltros()[indice].tipo == TipoFiltro::EstereoParaMono) &&
            audioCarregado->get_num_canais() != 2) {
            QMessageBox::warning(this, "Áudio incompatível",
                "A cadeia contém um filtro que requer WAV estéreo (2 canais).");
            return;
        }
    }

    // Lista da tela -> CadeiaFiltros real (classes do grupo)
    QList<QVariantList> itens;
    for (int i = 0; i < quantidade; ++i)
        itens << listaCadeia->item(i)->data(Qt::UserRole).toList();

    CadeiaMontada montada;
    try {
        montada = montarCadeia(itens);
    } catch (const std::exception &erro) {
        QMessageBox::critical(this, "Erro ao preparar filtros",
                              QString::fromUtf8(erro.what()));
        return;
    } catch (...) {
        QMessageBox::critical(this, "Erro ao preparar filtros",
                              "Ocorreu um erro inesperado ao montar a cadeia.");
        return;
    }

    if (!montada.erro.isEmpty()) {
        QMessageBox::critical(this, "Erro", montada.erro);
        return;
    }
    if (!montada.cadeia) {
        QMessageBox::critical(this, "Erro ao preparar filtros",
                              "Nao foi possivel criar a cadeia de filtros.");
        return;
    }
    if (montada.cadeia->get_quantidade() == 0 && !recortar) {
        QMessageBox::warning(this, "Filtros indisponíveis",
            "Nenhum filtro da cadeia existe ainda no núcleo do projeto:\n\n- "
            + montada.ignorados.join("\n- "));
        return;
    }
    if (!montada.ignorados.isEmpty()) {
        auto resposta = QMessageBox::question(
            this, "Filtros indisponíveis",
            "Estes filtros ainda não existem no núcleo do projeto e serão ignorados:\n\n- "
                + montada.ignorados.join("\n- ") + "\n\nContinuar mesmo assim?",
            QMessageBox::Yes | QMessageBox::No, QMessageBox::No);
        if (resposta != QMessageBox::Yes)
            return;
    }

#if GUI_COM_AUDIO
    reprodutor->parar();  // não manter ponteiros de amostras durante processamento in-place
#endif
    definirOcupado(true);
    audioResultado.reset();
    audioProcessado = false;
    ondaProcessada->limpar();
    statusBar()->showMessage("Processando áudio, aguarde...");

    QProgressDialog progresso(recortar ? "Recortando áudio..." : "Aplicando filtros ao áudio...",
                              QString(), 0, 0, this);
    progresso.setWindowTitle("Processamento em andamento");
    progresso.setCancelButton(nullptr);
    progresso.setWindowModality(Qt::ApplicationModal);
    progresso.setMinimumDuration(0);
    progresso.show();
    QApplication::setOverrideCursor(Qt::WaitCursor);
    QCoreApplication::processEvents(QEventLoop::ExcludeUserInputEvents);

    QString mensagemErro;
    try {
        // O original fica intacto; a releitura interna prepara o novo resultado.
        const QString entrada = caminhoCarregado;   // o mesmo arquivo que foi carregado e validado
        auto resultado = GerenciadorArquivoWav::carregar(entrada.toStdString());
        if (!resultado)
            throw std::runtime_error("Não foi possível ler o WAV original para reprocessar.");
        if (recortar) {
            const double inicioMs = inicioCorte->value() * 1000.0;
            const double fimMs = corteAteOFim->isChecked()
                ? 1000.0 * fimCorte->maximum() : fimCorte->value() * 1000.0;
            if (modoCorte->currentIndex() == 0) {
                // Mantém o intervalo selecionado usando o CortadorAudio do núcleo.
                CortadorAudio::cortar(*resultado, inicioMs,
                    corteAteOFim->isChecked() ? CortadorAudio::ate_o_fim : fimMs);
            } else {
                // Remove o intervalo e junta as duas partes restantes.
                // Adaptação localizada na GUI, sem modificar o núcleo.
                RecorteAudioGui::removerIntervalo(*resultado, inicioMs, fimMs);
            }
        }
        if (montada.cadeia->get_quantidade() > 0)
            montada.cadeia->processar(*resultado);
        audioResultado = std::move(resultado);
        ondaProcessada->definirAudio(*audioResultado);
        audioProcessado = true;
        const int quantidadeAplicada = montada.cadeia->get_quantidade();
        const QString operacao = recortar
            ? (quantidadeAplicada > 0 ? "recortado e processado" : "recortado")
            : "processado";
        statusBar()->showMessage(
            QString("Áudio %1 com %2 filtro(s); %3 ignorado(s). Pronto para exportar.")
                .arg(operacao).arg(quantidadeAplicada).arg(montada.ignorados.size()));
    } catch (const std::exception &erro) {
        mensagemErro = QString::fromUtf8(erro.what());
    } catch (...) {
        mensagemErro = "Falha inesperada durante o processamento.";
    }

    QApplication::restoreOverrideCursor();
    progresso.close();
    definirOcupado(false);
    if (!mensagemErro.isEmpty()) {
        statusBar()->showMessage("Falha no processamento; o WAV original foi preservado.");
        QMessageBox::critical(this, "Erro ao processar áudio",
            mensagemErro + "\nO original foi preservado; você pode tentar novamente.");
    }
}

// ---------- Arquivos recentes e arrastar/soltar ----------
void InterfaceGrafica::atualizarMenuRecentes() {
    menuRecentes->clear();
    QSettings configuracao("INF112", "Na Escuta");
    const QStringList recentes = configuracao.value("arquivosRecentes").toStringList();
    if (recentes.isEmpty()) {
        QAction *aviso = menuRecentes->addAction("Nenhum arquivo recente");
        aviso->setEnabled(false);
    }
    for (const QString &caminho : recentes) {
        QAction *acao = menuRecentes->addAction(QFileInfo(caminho).fileName());
        acao->setToolTip(caminho);
        acao->setEnabled(QFileInfo::exists(caminho));
        connect(acao, &QAction::triggered, this, [this, caminho]() {
            campoEntrada->setText(caminho);
            carregar();
        });
    }
}

void InterfaceGrafica::registrarArquivoRecente(const QString &caminho) {
    QSettings configuracao("INF112", "Na Escuta");
    QStringList recentes = configuracao.value("arquivosRecentes").toStringList();
    const QString absoluto = QFileInfo(caminho).absoluteFilePath();
    recentes.removeAll(absoluto);
    recentes.prepend(absoluto);
    while (recentes.size() > 5)
        recentes.removeLast();
    configuracao.setValue("arquivosRecentes", recentes);
}

void InterfaceGrafica::dragEnterEvent(QDragEnterEvent *evento) {
    if (evento->mimeData()->hasUrls()) {
        for (const QUrl &url : evento->mimeData()->urls()) {
            if (url.isLocalFile() && url.toLocalFile().endsWith(".wav", Qt::CaseInsensitive)) {
                evento->acceptProposedAction();
                return;
            }
        }
    }
    evento->ignore();
}

void InterfaceGrafica::dropEvent(QDropEvent *evento) {
    if (!evento->mimeData()->hasUrls()) return;
    for (const QUrl &url : evento->mimeData()->urls()) {
        if (url.isLocalFile() && url.toLocalFile().endsWith(".wav", Qt::CaseInsensitive)) {
            campoEntrada->setText(url.toLocalFile());
            carregar();
            evento->acceptProposedAction();
            return;
        }
    }
}

// ---------- Barra do reprodutor ----------
void InterfaceGrafica::atualizarProgressoReproducao() {
#if GUI_COM_AUDIO
    if (reprodutor && reprodutor->tocando()) {
        const int duracao = static_cast<int>(reprodutor->duracaoMs());
        const int posicao = static_cast<int>(reprodutor->posicaoMs());
        sliderProgresso->setRange(0, duracao);
        if (!sliderProgresso->isSliderDown())
            sliderProgresso->setValue(posicao);
        rotuloTempo->setText(textoTempo(posicao) + " / " + textoTempo(duracao));
        return;
    }
#endif
    sliderProgresso->setRange(0, 0);
    rotuloTempo->setText("00:00 / 00:00");
}
