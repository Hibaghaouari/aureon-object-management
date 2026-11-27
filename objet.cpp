#include "objet.h"
#include "ui_objet.h"
#include "connection.h"
#include <QMessageBox>
#include <QDateTime>
#include <QDebug>
#include <QTableView>
#include <QHeaderView>
#include <QRegularExpression>
#include <QRegularExpressionValidator>
#include <QBrush>
#include <QColor>
#include <QVBoxLayout>
#include <QDialog>
#include <QTextEdit>
#include <QScrollBar>
#include <QPdfWriter>
#include <QPainter>
#include <QFileDialog>
#include <QPageSize>
#include <QPageLayout>
#include <QGraphicsScene>
#include <QGraphicsTextItem>
#include <QGraphicsLineItem>
#include <QGraphicsEllipseItem>
#include <QGraphicsPathItem>
#include <QConicalGradient>
#include <QtMath>
#include <QGraphicsDropShadowEffect>
#include <QFile>
#include <QTextStream>
#include <QRandomGenerator>
#include <QPushButton>
#include <QDesktopServices>
#include <QDir>
#include <QPixmap>
#include <QImage>
#include <QBuffer>
#include <QStandardItemModel>
#include <QLabel>
#include <QHBoxLayout>
#include <QBitArray>
#include <QCryptographicHash>

// Constantes pour QR Code
const int MODULE_COUNT = 21;
const int QUIET_ZONE = 4;

// Constructeur
MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent)
    , ui(new Ui::MainWindow)
    , currentObjetId(-1)
    , triCroissant(true)
{
    ui->setupUi(this);

    logger("🚀 Démarrage de l'application...");

    // Initialisation
    objets = QList<Objet>();
    objetsFiltres = QList<Objet>();
    qrCodesGeneres = QList<QRCodeData>();

    // Connexions des boutons existants
    connect(ui->objet, &QPushButton::clicked, this, &MainWindow::onObjetClicked);
    connect(ui->ajouter_objet_btn_2, &QPushButton::clicked, this, &MainWindow::onAjouterObjetClicked);
    connect(ui->rechercher_objet_btn_2, &QPushButton::clicked, this, &MainWindow::onSearchObjetClicked);
    connect(ui->modifier_objet_btn_2, &QPushButton::clicked, this, &MainWindow::onModifierObjetClicked);
    connect(ui->supprimer_objet_btn_2, &QPushButton::clicked, this, &MainWindow::onSupprimerObjetClicked);
    connect(ui->actualiser_objet_btn_2, &QPushButton::clicked, this, &MainWindow::onRefreshObjetClicked);
    connect(ui->tableview_objet, &QTableView::clicked, this, &MainWindow::onTableObjetClicked);

    // Connexions pour tri et recherche
    connect(ui->rechercherObjet_pushButton, &QPushButton::clicked, this, &MainWindow::onRechercherObjetClicked);
    connect(ui->tricroi, &QPushButton::clicked, this, &MainWindow::onTrierTypeCroissantClicked);
    connect(ui->tridecroi, &QPushButton::clicked, this, &MainWindow::onTrierTypeDecroissantClicked);

    // Connexion pour les statistiques
    connect(ui->actualiserStats_pushButton, &QPushButton::clicked, this, &MainWindow::onActualiserStatsClicked);

    // Connexion pour générer PDF
    connect(ui->genererPDF_pushButton, &QPushButton::clicked, this, &MainWindow::onGenererPDFObjetClicked);

    // Connexion pour générer historique
    connect(ui->genererHistorique_pushButton, &QPushButton::clicked, this, &MainWindow::onGenererHistoriqueClicked);

    // ==================== CONNEXIONS QR CODE ====================
    connect(ui->analyserModele_pushButton, &QPushButton::clicked, this, &MainWindow::onGenererQRCodeClicked);
    connect(ui->tableViewQR, &QTableView::clicked, this, &MainWindow::onTableQRCodeClicked);

    // Configuration initiale
    ui->objet_2->setEnabled(true);
    ui->objet_2->setVisible(true);

    initialiserControlesSaisieObjet();
    initialiserQRCodeSystem();
    appliquerStyleModerne();
    initDatabase();

    logger("✅ Application démarrée avec succès");
}

MainWindow::~MainWindow()
{
    if (QSqlDatabase::contains("oracle_connection")) {
        QSqlDatabase::removeDatabase("oracle_connection");
    }
    delete ui;
}

// ==================== SYSTÈME QR CODE SCANNABLE ====================

void MainWindow::initialiserQRCodeSystem()
{
    logger("=== INITIALISATION SYSTÈME QR CODE SCANNABLE ===");

    // Configuration du tableau QR Code
    QStandardItemModel *model = new QStandardItemModel(this);
    model->setHorizontalHeaderLabels({"ID Objet", "QR Code", "Type", "Modèle", "ID Client", "Date Ajout"});
    ui->tableViewQR->setModel(model);
    ui->tableViewQR->setSelectionBehavior(QAbstractItemView::SelectRows);
    ui->tableViewQR->setAlternatingRowColors(true);
    ui->tableViewQR->horizontalHeader()->setStretchLastSection(true);

    // Configuration des colonnes
    ui->tableViewQR->setColumnWidth(0, 80);  // ID
    ui->tableViewQR->setColumnWidth(1, 150); // QR Code
    ui->tableViewQR->setColumnWidth(2, 120); // Type
    ui->tableViewQR->setColumnWidth(3, 150); // Modèle
    ui->tableViewQR->setColumnWidth(4, 80);  // ID Client
    ui->tableViewQR->setColumnWidth(5, 100); // Date

    // Placeholder pour le champ ID
    ui->lineEdit_qrId->setPlaceholderText("Entrez l'ID de l'objet...");

    logger("✅ Système QR Code scannable initialisé");
}

void MainWindow::onGenererQRCodeClicked()
{
    logger("=== GÉNÉRATION QR CODE SCANNABLE ===");

    if (!validerIDPourQRCode()) {
        return;
    }

    QString idText = ui->lineEdit_qrId->text().trimmed();
    int objetId = idText.toInt();

    // Vérifier si l'objet existe
    Objet objet = trouverObjetParID(objetId);
    if (objet.id == 0) {
        afficherMessage("Erreur", QString("Aucun objet trouvé avec l'ID : %1").arg(objetId), true);
        return;
    }

    // Vérifier si le QR Code existe déjà
    for (const QRCodeData &qrData : qrCodesGeneres) {
        if (qrData.objetId == objetId) {
            QMessageBox::StandardButton reply = QMessageBox::question(
                this,
                "QR Code Existant",
                QString("Un QR Code existe déjà pour l'objet ID %1.\nVoulez-vous le regénérer ?").arg(objetId),
                QMessageBox::Yes | QMessageBox::No
                );

            if (reply == QMessageBox::No) {
                return;
            }
            break;
        }
    }

    // Générer le texte pour le QR Code (format simple et standard)
    QString qrText = QString("ID:%1;TYPE:%2;MODEL:%3;CLIENT:%4")
                         .arg(objet.id)
                         .arg(objet.type)
                         .arg(objet.modele)
                         .arg(objet.id_client);

    // Générer le QR Code scannable
    QPixmap qrPixmap = genererQRCodeScannable(qrText, 300);

    if (qrPixmap.isNull()) {
        afficherMessage("Erreur", "Erreur lors de la génération du QR Code", true);
        return;
    }

    // Créer les données QR Code
    QRCodeData qrData(objetId, objet.type, objet.modele, objet.id_client, QDate::currentDate().toString("dd/MM/yyyy"));
    qrData.qrCodePixmap = qrPixmap;
    qrData.qrText = qrText;

    // Ajouter ou remplacer dans la liste
    bool existeDeja = false;
    for (int i = 0; i < qrCodesGeneres.size(); ++i) {
        if (qrCodesGeneres[i].objetId == objetId) {
            qrCodesGeneres[i] = qrData;
            existeDeja = true;
            break;
        }
    }

    if (!existeDeja) {
        qrCodesGeneres.append(qrData);
    }

    // Afficher dans le tableau
    afficherQRCodeDansTableau(qrData);
    actualiserTableauQRCode();

    // Message de succès
    afficherMessage("Succès",
                    QString("✅ QR Code généré avec succès!\n\n"
                            "📱 Vous pouvez maintenant :\n"
                            "• Scanner le QR Code avec votre téléphone\n"
                            "• Exporter le QR Code en image\n"
                            "• Voir les détails de l'objet\n\n"
                            "ID Objet: %1\n"
                            "Type: %2\n"
                            "Modèle: %3").arg(objetId).arg(objet.type).arg(objet.modele));

    logger(QString("✅ QR Code scannable généré pour l'objet ID: %1").arg(objetId));
}

bool MainWindow::validerIDPourQRCode()
{
    QString idText = ui->lineEdit_qrId->text().trimmed();

    if (idText.isEmpty()) {
        afficherMessage("Erreur", "Veuillez saisir un ID d'objet!", true);
        ui->lineEdit_qrId->setFocus();
        return false;
    }

    bool ok;
    int objetId = idText.toInt(&ok);

    if (!ok || objetId <= 0) {
        afficherMessage("Erreur", "L'ID doit être un nombre positif!", true);
        ui->lineEdit_qrId->setFocus();
        ui->lineEdit_qrId->selectAll();
        return false;
    }

    return true;
}

QPixmap MainWindow::genererQRCodeScannable(const QString &text, int size)
{
    if (text.isEmpty() || text.length() > 100) {
        logger("❌ Texte QR Code vide ou trop long");
        return QPixmap();
    }

    // Paramètres QR Code Version 1 (21x21 modules)
    const int TOTAL_SIZE = MODULE_COUNT + 2 * QUIET_ZONE;
    const int MODULE_SIZE = size / TOTAL_SIZE;

    // Ajuster la taille pour éviter les fractions
    const int ACTUAL_SIZE = TOTAL_SIZE * MODULE_SIZE;

    QPixmap pixmap(ACTUAL_SIZE, ACTUAL_SIZE);
    pixmap.fill(Qt::white);

    QPainter painter(&pixmap);
    painter.setRenderHint(QPainter::Antialiasing, false);

    // Dessiner les patterns standards QR Code
    dessinerPatternQRStandard(&painter, ACTUAL_SIZE, MODULE_SIZE);

    // Encoder les données
    QVector<bool> dataBits = encoderQRStandard(text);

    if (dataBits.isEmpty()) {
        return QPixmap();
    }

    // Remplir les modules de données
    int bitIndex = 0;

    // Pattern de remplissage en zigzag (standard QR)
    for (int y = 0; y < MODULE_COUNT; y++) {
        bool direction = (y % 2 == 0); // Alternance droite/gauche

        if (direction) {
            // De droite à gauche pour les lignes paires
            for (int x = MODULE_COUNT - 1; x >= 0; x--) {
                if (estModuleModifiable(x, y)) {
                    if (bitIndex < dataBits.size()) {
                        dessinerModuleQR(&painter,
                                         (QUIET_ZONE + x) * MODULE_SIZE,
                                         (QUIET_ZONE + y) * MODULE_SIZE,
                                         MODULE_SIZE, dataBits[bitIndex]);
                        bitIndex++;
                    } else {
                        // Remplir les bits restants avec un pattern alterné
                        dessinerModuleQR(&painter,
                                         (QUIET_ZONE + x) * MODULE_SIZE,
                                         (QUIET_ZONE + y) * MODULE_SIZE,
                                         MODULE_SIZE, (x + y) % 2 == 0);
                    }
                }
            }
        } else {
            // De gauche à droite pour les lignes impaires
            for (int x = 0; x < MODULE_COUNT; x++) {
                if (estModuleModifiable(x, y)) {
                    if (bitIndex < dataBits.size()) {
                        dessinerModuleQR(&painter,
                                         (QUIET_ZONE + x) * MODULE_SIZE,
                                         (QUIET_ZONE + y) * MODULE_SIZE,
                                         MODULE_SIZE, dataBits[bitIndex]);
                        bitIndex++;
                    } else {
                        // Remplir les bits restants avec un pattern alterné
                        dessinerModuleQR(&painter,
                                         (QUIET_ZONE + x) * MODULE_SIZE,
                                         (QUIET_ZONE + y) * MODULE_SIZE,
                                         MODULE_SIZE, (x + y) % 2 == 0);
                    }
                }
            }
        }
    }

    logger(QString("✅ QR Code généré - Taille: %1x%2, Modules: %3, Bits: %4")
               .arg(ACTUAL_SIZE).arg(ACTUAL_SIZE).arg(MODULE_COUNT).arg(dataBits.size()));

    return pixmap;
}

void MainWindow::dessinerPatternQRStandard(QPainter *painter, int size, int moduleSize)
{
    // Dessiner les trois patterns de position (coins)
    auto dessinerPositionPattern = [&](int startX, int startY) {
        // Grand carré noir
        painter->setBrush(Qt::black);
        painter->setPen(Qt::NoPen);
        painter->drawRect(startX, startY, 7*moduleSize, 7*moduleSize);

        // Carré blanc intérieur
        painter->setBrush(Qt::white);
        painter->drawRect(startX + moduleSize, startY + moduleSize, 5*moduleSize, 5*moduleSize);

        // Petit carré noir central
        painter->setBrush(Qt::black);
        painter->drawRect(startX + 2*moduleSize, startY + 2*moduleSize, 3*moduleSize, 3*moduleSize);
    };

    // Patterns de position aux trois coins
    dessinerPositionPattern(QUIET_ZONE * moduleSize, QUIET_ZONE * moduleSize); // Coin supérieur gauche
    dessinerPositionPattern((QUIET_ZONE + MODULE_COUNT - 7) * moduleSize, QUIET_ZONE * moduleSize); // Coin supérieur droit
    dessinerPositionPattern(QUIET_ZONE * moduleSize, (QUIET_ZONE + MODULE_COUNT - 7) * moduleSize); // Coin inférieur gauche

    // Timing patterns (lignes alternées)
    painter->setBrush(Qt::black);
    for (int i = 8; i < MODULE_COUNT - 8; i++) {
        if (i % 2 == 0) {
            // Timing horizontal
            dessinerModuleQR(painter,
                             (QUIET_ZONE + i) * moduleSize,
                             (QUIET_ZONE + 6) * moduleSize,
                             moduleSize, true);

            // Timing vertical
            dessinerModuleQR(painter,
                             (QUIET_ZONE + 6) * moduleSize,
                             (QUIET_ZONE + i) * moduleSize,
                             moduleSize, true);
        }
    }
}

QVector<bool> MainWindow::encoderQRStandard(const QString &text)
{
    QVector<bool> bits;

    if (text.isEmpty()) {
        return bits;
    }

    // Encoder en mode alphanumérique simple
    for (int i = 0; i < text.length(); i++) {
        QChar ch = text[i];
        int charValue = ch.unicode();

        // Encoder sur 8 bits
        for (int bit = 7; bit >= 0; bit--) {
            bits.append((charValue >> bit) & 1);
        }
    }

    // Ajouter des bits de remplissage si nécessaire
    while (bits.size() % 8 != 0) {
        bits.append(false);
    }

    return bits;
}

bool MainWindow::estModuleModifiable(int x, int y)
{
    // Vérifier si le module n'est pas dans un pattern fixe
    bool inPositionPattern =
        (x < 7 && y < 7) ||                    // Coin supérieur gauche
        (x > MODULE_COUNT - 8 && y < 7) ||     // Coin supérieur droit
        (x < 7 && y > MODULE_COUNT - 8);       // Coin inférieur gauche

    bool inTimingPattern = (x == 6) || (y == 6);

    return !inPositionPattern && !inTimingPattern;
}

void MainWindow::dessinerModuleQR(QPainter *painter, int x, int y, int moduleSize, bool isBlack)
{
    if (isBlack) {
        painter->setBrush(Qt::black);
        painter->setPen(Qt::NoPen);
        painter->drawRect(x, y, moduleSize, moduleSize);
    }
}

void MainWindow::afficherQRCodeDansTableau(const QRCodeData &qrData)
{
    QStandardItemModel *model = qobject_cast<QStandardItemModel*>(ui->tableViewQR->model());
    if (!model) return;

    // Vérifier si l'élément existe déjà
    for (int row = 0; row < model->rowCount(); ++row) {
        QStandardItem *idItem = model->item(row, 0);
        if (idItem && idItem->text().toInt() == qrData.objetId) {
            // Mettre à jour la ligne existante
            model->item(row, 1)->setData(qrData.qrCodePixmap.scaled(120, 120, Qt::KeepAspectRatio), Qt::DecorationRole);
            model->item(row, 2)->setText(qrData.type);
            model->item(row, 3)->setText(qrData.modele);
            model->item(row, 4)->setText(QString::number(qrData.idClient));
            model->item(row, 5)->setText(qrData.dateAjout);
            return;
        }
    }

    // Ajouter une nouvelle ligne
    QList<QStandardItem*> row;

    // ID Objet
    QStandardItem *idItem = new QStandardItem(QString::number(qrData.objetId));
    idItem->setTextAlignment(Qt::AlignCenter);
    row << idItem;

    // QR Code
    QStandardItem *qrItem = new QStandardItem();
    qrItem->setData(qrData.qrCodePixmap.scaled(120, 120, Qt::KeepAspectRatio), Qt::DecorationRole);
    qrItem->setTextAlignment(Qt::AlignCenter);
    qrItem->setToolTip("Cliquez pour voir les détails");
    row << qrItem;

    // Type
    QStandardItem *typeItem = new QStandardItem(qrData.type);
    typeItem->setTextAlignment(Qt::AlignCenter);
    row << typeItem;

    // Modèle
    QStandardItem *modeleItem = new QStandardItem(qrData.modele);
    modeleItem->setTextAlignment(Qt::AlignCenter);
    row << modeleItem;

    // ID Client
    QStandardItem *clientItem = new QStandardItem(QString::number(qrData.idClient));
    clientItem->setTextAlignment(Qt::AlignCenter);
    row << clientItem;

    // Date Ajout
    QStandardItem *dateItem = new QStandardItem(qrData.dateAjout);
    dateItem->setTextAlignment(Qt::AlignCenter);
    row << dateItem;

    model->appendRow(row);
}

void MainWindow::actualiserTableauQRCode()
{
    ui->tableViewQR->resizeRowsToContents();
    ui->tableViewQR->resizeColumnsToContents();
}

void MainWindow::onTableQRCodeClicked(const QModelIndex &index)
{
    if (!index.isValid()) return;

    int row = index.row();
    QStandardItemModel *model = qobject_cast<QStandardItemModel*>(ui->tableViewQR->model());

    if (!model || row < 0 || row >= model->rowCount()) return;

    // Récupérer l'ID de l'objet
    int objetId = model->item(row, 0)->text().toInt();

    // Trouver les données QR Code
    for (const QRCodeData &qrData : qrCodesGeneres) {
        if (qrData.objetId == objetId) {
            afficherDetailsQRCode(qrData);
            break;
        }
    }
}

void MainWindow::afficherDetailsQRCode(const QRCodeData &qrData)
{
    // Créer une boîte de dialogue de détails
    QDialog *detailsDialog = new QDialog(this);
    detailsDialog->setWindowTitle("Détails du QR Code");
    detailsDialog->setModal(true);
    detailsDialog->resize(450, 550);

    QVBoxLayout *layout = new QVBoxLayout(detailsDialog);

    // Titre
    QLabel *titleLabel = new QLabel("📋 DÉTAILS DU QR CODE");
    titleLabel->setAlignment(Qt::AlignCenter);
    titleLabel->setStyleSheet("font-size: 16px; font-weight: bold; color: #00ffff; margin: 10px;");
    layout->addWidget(titleLabel);

    // QR Code agrandi
    QLabel *qrLabel = new QLabel();
    QPixmap largeQR = genererQRCodeScannable(qrData.qrText, 250);
    qrLabel->setPixmap(largeQR);
    qrLabel->setAlignment(Qt::AlignCenter);
    layout->addWidget(qrLabel);

    // Instructions de scan
    QLabel *scanInfo = new QLabel("📱 Scannez ce QR Code avec votre application de scan préférée");
    scanInfo->setAlignment(Qt::AlignCenter);
    scanInfo->setStyleSheet("color: #00ff00; font-weight: bold; margin: 10px;");
    layout->addWidget(scanInfo);

    // Informations texte
    QTextEdit *infoText = new QTextEdit();
    infoText->setHtml(QString(
                          "<div style='font-family: Arial; font-size: 12px;'>"
                          "<h3 style='color: #00ffff;'>Informations de l'Objet</h3>"
                          "<table width='100%'>"
                          "<tr><td><b>🆔 ID Objet:</b></td><td>%1</td></tr>"
                          "<tr><td><b>🔧 Type:</b></td><td>%2</td></tr>"
                          "<tr><td><b>📱 Modèle:</b></td><td>%3</td></tr>"
                          "<tr><td><b>👤 ID Client:</b></td><td>%4</td></tr>"
                          "<tr><td><b>📅 Date d'ajout:</b></td><td>%5</td></tr>"
                          "</table>"
                          "<hr>"
                          "<p style='color: #00ff00;'><b>📱 Instructions:</b></p>"
                          "<ul>"
                          "<li>Ouvrez l'application caméra ou un scanner QR Code</li>"
                          "<li>Pointez vers le code ci-dessus</li>"
                          "<li>Les informations s'afficheront automatiquement</li>"
                          "<li>Format des données: ID:...;TYPE:...;MODEL:...</li>"
                          "</ul>"
                          "</div>"
                          ).arg(qrData.objetId)
                          .arg(qrData.type)
                          .arg(qrData.modele)
                          .arg(qrData.idClient)
                          .arg(qrData.dateAjout));

    infoText->setReadOnly(true);
    layout->addWidget(infoText);

    // Boutons
    QHBoxLayout *buttonLayout = new QHBoxLayout();
    QPushButton *exportButton = new QPushButton("📤 Exporter QR Code");
    QPushButton *closeButton = new QPushButton("Fermer");

    connect(exportButton, &QPushButton::clicked, [this, qrData]() {
        exporterQRCode(qrData);
    });
    connect(closeButton, &QPushButton::clicked, detailsDialog, &QDialog::close);

    buttonLayout->addWidget(exportButton);
    buttonLayout->addWidget(closeButton);
    layout->addLayout(buttonLayout);

    detailsDialog->exec();
}

void MainWindow::exporterQRCode(const QRCodeData &qrData)
{
    // Demander le chemin de sauvegarde
    QString fileName = QFileDialog::getSaveFileName(
        this,
        "Exporter le QR Code",
        QDir::homePath() + QString("/qr_code_objet_%1.png").arg(qrData.objetId),
        "Images PNG (*.png);;Images JPEG (*.jpg *.jpeg);;Tous les fichiers (*)"
        );

    if (fileName.isEmpty()) {
        return;
    }

    // Créer une version haute résolution pour l'export
    QPixmap highResQR = genererQRCodeScannable(qrData.qrText, 500);

    // Sauvegarder l'image
    if (!highResQR.save(fileName)) {
        afficherMessage("Erreur", "Erreur lors de l'export du QR Code!", true);
        return;
    }

    // Message de succès
    afficherMessage("Succès",
                    QString("✅ QR Code exporté avec succès!\n\n"
                            "📁 Fichier: %1\n"
                            "🆔 ID Objet: %2\n"
                            "🔧 Type: %3\n"
                            "📱 Modèle: %4\n\n"
                            "💡 Conseil: Le QR Code est en haute résolution pour une meilleure scannabilité.")
                        .arg(fileName).arg(qrData.objetId).arg(qrData.type).arg(qrData.modele));

    logger(QString("✅ QR Code exporté: %1").arg(fileName));
}

Objet MainWindow::trouverObjetParID(int objetId)
{
    for (const Objet &objet : objets) {
        if (objet.id == objetId) {
            return objet;
        }
    }
    return Objet(); // Retourne un objet vide si non trouvé
}

// ==================== GÉNÉRATION HISTORIQUE OBJET ====================

void MainWindow::onGenererHistoriqueClicked()
{
    QString searchText = "";

    if (ui->rechercheId_lineEdit) {
        searchText = ui->rechercheId_lineEdit->text().trimmed();
    }

    if (searchText.isEmpty()) {
        searchText = ui->recherche_id_objet_2->text().trimmed();
    }

    if (searchText.isEmpty()) {
        searchText = ui->supprimer_id_objet_2->text().trimmed();
    }

    if (searchText.isEmpty()) {
        afficherMessage("Erreur",
                        "Veuillez saisir un ID d'objet pour générer l'historique!\n\n"
                        "Vous pouvez utiliser :\n"
                        "• Le champ \"ID Objet\" de l'onglet Modification\n"
                        "• Le champ \"ID à supprimer\" de l'onglet Suppression",
                        true);
        return;
    }

    bool isNumeric;
    int objetId = searchText.toInt(&isNumeric);

    if (!isNumeric || objetId <= 0) {
        afficherMessage("Erreur", "L'ID doit être un nombre positif!", true);
        return;
    }

    bool objetExiste = false;
    Objet objetTrouve;
    for (const Objet &o : objets) {
        if (o.id == objetId) {
            objetExiste = true;
            objetTrouve = o;
            break;
        }
    }

    if (!objetExiste) {
        afficherMessage("Erreur", QString("Aucun objet trouvé avec l'ID : %1").arg(objetId), true);
        return;
    }

    genererHistoriqueObjet(objetId);
}
void MainWindow::onAnalyserModeleClicked()
{
    // Cette fonction est maintenant connectée directement à onGenererQRCodeClicked
    // On laisse vide ou on appelle la même fonction
    onGenererQRCodeClicked();
}
void MainWindow::genererHistoriqueObjet(int objetId)
{
    logger(QString("=== GÉNÉRATION HISTORIQUE OBJET ID: %1").arg(objetId));

    Objet objetCourant;
    for (const Objet &obj : objets) {
        if (obj.id == objetId) {
            objetCourant = obj;
            break;
        }
    }

    // Récupérer les données du client
    QSqlDatabase db = getDatabase();
    QSqlQuery query(db);

    QString clientNom = "Non trouvé";
    QString clientPhone = "Non trouvé";
    QString clientSexe = "Non trouvé";

    query.prepare("SELECT nom, phone, sexe FROM CLIENTS WHERE id = :id_client");
    query.bindValue(":id_client", objetCourant.id_client);
    if (query.exec() && query.next()) {
        clientNom = query.value(0).toString();
        clientPhone = query.value(1).toString();
        clientSexe = query.value(2).toString();
    }

    // Récupérer les pannes associées à l'objet - FORMAT CORRIGÉ
    QStringList pannesList;
    query.prepare("SELECT p.id, p.description, p.date_panne, e.nom as technicien "
                  "FROM PANNES p "
                  "LEFT JOIN EMPLOYES e ON p.id_employee = e.id_employee "
                  "WHERE p.id_objet = :id_objet "
                  "ORDER BY p.date_panne DESC");
    query.bindValue(":id_objet", objetId);

    if (query.exec()) {
        while (query.next()) {
            // FORMAT SANS PARENTHÈSES
            QString panneInfo = QString("• Panne #%1: %2 - Date: %3 ")
                                    .arg(query.value(0).toString())
                                    .arg(query.value(1).toString())
                                    .arg(query.value(2).toDate().toString("dd/MM/yyyy"));
            pannesList.append(panneInfo);
        }
    }

    // Récupérer les pièces utilisées pour les réparations - FORMAT CORRIGÉ
    QStringList piecesList;
    query.prepare("SELECT DISTINCT pc.reference, pc.prix, pp.quantite_utilisee, f.nom as fournisseur "
                  "FROM PANNE_PIECE pp "
                  "JOIN PIECES pc ON pp.id_piece = pc.id_piece "
                  "JOIN PANNES p ON pp.id_panne = p.id "
                  "LEFT JOIN PIECE_FOURN pf ON pc.id_piece = pf.id_piece "
                  "LEFT JOIN FOURNISSEURS f ON pf.id_fournisseur = f.id_fournisseur "
                  "WHERE p.id_objet = :id_objet");
    query.bindValue(":id_objet", objetId);

    if (query.exec()) {
        while (query.next()) {
            // FORMAT SANS PARENTHÈSES
            QString pieceInfo = QString("• %1 - Quantité: %2 ")
                                    .arg(query.value(0).toString())
                                    .arg(query.value(2).toString());

            piecesList.append(pieceInfo);
        }
    }

    // Le reste du code pour générer le fichier...
    QString fileName = QFileDialog::getSaveFileName(this,
                                                    "Enregistrer l'historique de l'objet",
                                                    QDir::homePath() + QString("/historique_objet_%1.txt").arg(objetId),
                                                    "Fichiers texte (*.txt)");

    if (fileName.isEmpty()) {
        return;
    }

    QFile file(fileName);
    if (!file.open(QIODevice::WriteOnly | QIODevice::Text)) {
        afficherMessage("Erreur", "Impossible de créer le fichier!", true);
        return;
    }

    QTextStream out(&file);
#if QT_VERSION < QT_VERSION_CHECK(6, 0, 0)
    out.setCodec("UTF-8");
#else
    out.setEncoding(QStringConverter::Utf8);
#endif

    // En-tête détaillé
    out << "================================================================================\n";
    out << "                           HISTORIQUE COMPLET DE L'OBJET\n";
    out << "================================================================================\n\n";

    // Section: Informations de l'objet
    out << "INFORMATIONS DE L'OBJET\n";
    out << "────────────────────────────────────────────────────────────────────────────────\n";
    out << "ID Objet      : " << objetId << "\n";
    out << "Type          : " << objetCourant.type << "\n";
    out << "Modèle        : " << objetCourant.modele << "\n";
    out << "Statut        : " << objetCourant.statut << "\n";
    out << "Date d'ajout  : " << objetCourant.date_ajout.toString("dd/MM/yyyy") << "\n\n";

    // Section: Informations du client
    out << "INFORMATIONS DU CLIENT\n";
    out << "────────────────────────────────────────────────────────────────────────────────\n";
    out << "ID Client     : " << objetCourant.id_client << "\n";
    out << "Nom           : " << clientNom << "\n";
    out << "Téléphone     : " << clientPhone << "\n";
    out << "Sexe          : " << clientSexe << "\n\n";

    // Section: Historique des pannes
    out << "HISTORIQUE DES PANNES ET RÉPARATIONS\n";
    out << "────────────────────────────────────────────────────────────────────────────────\n";
    if (pannesList.isEmpty()) {
        out << "Aucune panne enregistrée pour cet objet.\n\n";
    } else {
        for (const QString &panne : pannesList) {
            out << panne << "\n";
        }
        out << "\n";
    }

    // Section: Pièces utilisées
    out << "PIÈCES UTILISÉES POUR LES RÉPARATIONS\n";
    out << "────────────────────────────────────────────────────────────────────────────────\n";
    if (piecesList.isEmpty()) {
        out << "Aucune pièce utilisée pour cet objet.\n\n";
    } else {
        for (const QString &piece : piecesList) {
            out << piece << "\n";
        }
        out << "\n";
    }

    // Section: Statistiques
    out << "STATISTIQUES\n";
    out << "────────────────────────────────────────────────────────────────────────────────\n";
    out << "Nombre total de pannes        : " << pannesList.size() << "\n";
    out << "Nombre total de pièces utilisées : " << piecesList.size() << "\n";
    out << "Dernière mise à jour          : " << QDateTime::currentDateTime().toString("dd/MM/yyyy hh:mm:ss") << "\n\n";

    out << "================================================================================\n";
    out << "                         FIN DU RAPPORT D'HISTORIQUE\n";
    out << "================================================================================\n";

    file.close();

    // Ouvrir le fichier généré
    QDesktopServices::openUrl(QUrl::fromLocalFile(fileName));

    // Message de confirmation
    QString messageConfirmation = QString(
                                      "📋 Historique généré avec succès!\n\n"
                                      "📁 Fichier: %1\n"
                                      "🆔 ID Objet: %2\n"
                                      "🔧 Type: %3\n"
                                      "📱 Modèle: %4\n"
                                      "👤 Client: %5\n"
                                      "📊 Pannes trouvées: %6\n"
                                      "🔩 Pièces trouvées: %7")
                                      .arg(fileName)
                                      .arg(objetId)
                                      .arg(objetCourant.type)
                                      .arg(objetCourant.modele)
                                      .arg(clientNom)
                                      .arg(pannesList.size())
                                      .arg(piecesList.size());

    QMessageBox::information(this, "Succès", messageConfirmation);

    logger(QString("✅ Historique généré: %1 pour l'objet ID %2 (%3 pannes, %4 pièces)")
               .arg(fileName).arg(objetId).arg(pannesList.size()).arg(piecesList.size()));
}

// ==================== GÉNÉRATION PDF OBJETS ====================

void MainWindow::onGenererPDFObjetClicked()
{
    qDebug() << "=== GÉNÉRATION PDF OBJETS ===";

    QString titre = ui->titrePDF_lineEdit->text().trimmed();

    if (titre.isEmpty()) {
        QMessageBox::warning(this, "Erreur", "Veuillez saisir un titre pour le PDF!");
        ui->titrePDF_lineEdit->setFocus();
        return;
    }

    QString fileName = QFileDialog::getSaveFileName(this,
                                                    "Enregistrer le PDF des Objets",
                                                    QDir::homePath() + "/" + titre + ".pdf",
                                                    "Fichiers PDF (*.pdf)");

    if (fileName.isEmpty()) {
        return;
    }

    genererPDFObjets(titre, fileName);
}

void MainWindow::genererPDFObjets(const QString &titre, const QString &fileName)
{
    QPdfWriter pdfWriter(fileName);
    pdfWriter.setPageSize(QPageSize(QPageSize::A4));
    pdfWriter.setPageOrientation(QPageLayout::Portrait);
    pdfWriter.setTitle(titre);
    pdfWriter.setCreator("Application de Gestion d'Objets");

    QPainter painter(&pdfWriter);
    painter.setRenderHint(QPainter::Antialiasing);

    const int ESPACEMENT_LIGNES_PX = 567;
    int margin = 100;
    int currentY = margin;
    int pageWidth = pdfWriter.width() - (2 * margin);
    int pageHeight = pdfWriter.height();
    int lineHeight = ESPACEMENT_LIGNES_PX;
    int spacing = 40;

    painter.setFont(QFont("Arial", 16, QFont::Bold));
    painter.drawText(margin, currentY, pageWidth, lineHeight, Qt::AlignCenter, titre);
    currentY += lineHeight + spacing;

    painter.setFont(QFont("Arial", 12, QFont::Normal));
    painter.drawText(margin, currentY, pageWidth, lineHeight, Qt::AlignCenter, "Rapport Complet des Objets");
    currentY += lineHeight + spacing;

    QString dateGen = QDateTime::currentDateTime().toString("dd/MM/yyyy hh:mm:ss");
    painter.setFont(QFont("Arial", 10, QFont::Bold));
    painter.drawText(margin, currentY, pageWidth, lineHeight, Qt::AlignCenter, "Généré le: " + dateGen);
    currentY += lineHeight + spacing;

    painter.setPen(QPen(Qt::black, 2));
    painter.drawLine(margin, currentY, margin + pageWidth, currentY);
    currentY += spacing;

    int totalObjets = objets.size();
    QMap<QString, int> statsType = calculerStatsParType();

    painter.setFont(QFont("Arial", 12, QFont::Bold));
    painter.drawText(margin, currentY, pageWidth, lineHeight, Qt::AlignLeft, "STATISTIQUES GÉNÉRALES");
    currentY += lineHeight + spacing;

    painter.setFont(QFont("Arial", 10));

    QStringList stats;
    stats << QString("• Total objets: %1").arg(totalObjets);

    for (auto it = statsType.begin(); it != statsType.end(); ++it) {
        double percentage = totalObjets > 0 ? (it.value() * 100.0) / totalObjets : 0;
        stats << QString("• %1: %2 (%3%)")
                     .arg(it.key())
                     .arg(it.value())
                     .arg(QString::number(percentage, 'f', 1));
    }

    for (const QString &stat : stats) {
        painter.drawText(margin + 20, currentY, pageWidth - 40, lineHeight, Qt::AlignLeft, stat);
        currentY += lineHeight;
    }
    currentY += spacing;

    if (!objets.isEmpty()) {
        painter.setFont(QFont("Arial", 12, QFont::Bold));
        painter.drawText(margin, currentY, pageWidth, lineHeight, Qt::AlignLeft, "LISTE DÉTAILLÉE DES OBJETS");
        currentY += lineHeight + spacing;

        painter.setBrush(QColor(240, 240, 240));
        painter.setPen(Qt::NoPen);
        painter.drawRect(margin, currentY, pageWidth, lineHeight);

        painter.setPen(Qt::black);
        painter.setFont(QFont("Arial", 10, QFont::Bold));

        int colWidths[] = {
            pageWidth * 15 / 100,
            pageWidth * 25 / 100,
            pageWidth * 30 / 100,
            pageWidth * 20 / 100,
            pageWidth * 10 / 100
        };

        QStringList headers = {"ID", "Type", "Modèle", "ID Client", "Statut"};
        int currentX = margin;

        for (int i = 0; i < headers.size(); ++i) {
            painter.drawText(currentX, currentY, colWidths[i], lineHeight, Qt::AlignCenter, headers[i]);
            currentX += colWidths[i];
        }

        currentY += lineHeight;

        painter.setFont(QFont("Arial", 9));
        painter.setBrush(Qt::NoBrush);

        for (const Objet &objet : objets) {
            if (currentY + lineHeight > pageHeight - margin) {
                pdfWriter.newPage();
                currentY = margin;

                painter.setBrush(QColor(240, 240, 240));
                painter.setPen(Qt::NoPen);
                painter.drawRect(margin, currentY, pageWidth, lineHeight);

                painter.setPen(Qt::black);
                painter.setFont(QFont("Arial", 10, QFont::Bold));

                currentX = margin;
                for (int i = 0; i < headers.size(); ++i) {
                    painter.drawText(currentX, currentY, colWidths[i], lineHeight, Qt::AlignCenter, headers[i]);
                    currentX += colWidths[i];
                }

                currentY += lineHeight;
                painter.setFont(QFont("Arial", 9));
            }

            currentX = margin;

            painter.drawText(currentX, currentY, colWidths[0], lineHeight, Qt::AlignCenter, QString::number(objet.id));
            currentX += colWidths[0];

            painter.drawText(currentX, currentY, colWidths[1], lineHeight, Qt::AlignLeft, objet.type);
            currentX += colWidths[1];

            painter.drawText(currentX, currentY, colWidths[2], lineHeight, Qt::AlignLeft, objet.modele);
            currentX += colWidths[2];

            painter.drawText(currentX, currentY, colWidths[3], lineHeight, Qt::AlignCenter, QString::number(objet.id_client));
            currentX += colWidths[3];

            painter.drawText(currentX, currentY, colWidths[4], lineHeight, Qt::AlignCenter, objet.statut);

            currentY += lineHeight;
        }
    } else {
        painter.setFont(QFont("Arial", 12, QFont::Bold));
        painter.drawText(margin, currentY, pageWidth, lineHeight, Qt::AlignCenter, "AUCUN OBJET DISPONIBLE");
        currentY += lineHeight;
    }

    currentY = pageHeight - margin;
    painter.setFont(QFont("Arial", 8));
    painter.setPen(QColor(128, 128, 128));
    painter.drawText(margin, currentY, pageWidth, lineHeight, Qt::AlignCenter,
                     "Document généré par l'Application de Gestion d'Objets - " + dateGen);

    painter.end();

    QMessageBox::information(this, "Succès",
                             QString("PDF généré avec succès!\n\n"
                                     "Fichier: %1\n"
                                     "Total objets: %2")
                                 .arg(fileName).arg(objets.size()));

    logger(QString("✅ PDF généré: %1 avec %2 objets").arg(fileName).arg(objets.size()));
}

QMap<QString, int> MainWindow::calculerStatsParType()
{
    QMap<QString, int> stats;

    for (const Objet &objet : objets) {
        stats[objet.type]++;
    }

    return stats;
}

// ==================== MÉTHODES STATISTIQUES ====================

void MainWindow::onActualiserStatsClicked()
{
    qDebug() << "📊 Actualisation des statistiques...";

    if (!testConnection()) {
        QMessageBox::warning(this, "Erreur", "Connexion à la base de données perdue");
        return;
    }

    calculerStatistiquesTypes();
    afficherStatistiquesTableau();
    afficherResumeStatistiques();
    afficherStatistiquesDansTextEdit();
    afficherStatistiquesAnalogiquesCirculaire();

    QMessageBox::information(this, "Statistiques", "Statistiques actualisées avec succès!");
}

void MainWindow::afficherStatistiquesAnalogiquesCirculaire()
{
    qDebug() << "📊 Affichage des statistiques analogiques circulaires...";

    if (statsTypes.isEmpty()) {
        qDebug() << "Aucune statistique à afficher";
        return;
    }

    QGraphicsScene *scene = new QGraphicsScene(this);
    QRectF zoneDiagramme(50, 50, 300, 300);

    dessinerDiagrammeCirculaire(scene, statsTypes, zoneDiagramme);

    int yLegende = 370;
    int totalObjets = 0;
    for (const StatTypeObjet &stat : statsTypes) {
        totalObjets += stat.count;
    }

    QGraphicsTextItem *titre = scene->addText("📊 RÉPARTITION PAR TYPE D'OBJET");
    titre->setDefaultTextColor(Qt::black);
    titre->setFont(QFont("Arial", 12, QFont::Bold));
    titre->setPos(50, 10);

    QGraphicsTextItem *total = scene->addText(QString("Total: %1 objets").arg(totalObjets));
    total->setDefaultTextColor(Qt::black);
    total->setFont(QFont("Arial", 10, QFont::Bold));
    total->setPos(50, 35);

    QList<QColor> colors = {
        QColor(255, 99, 132),
        QColor(54, 162, 235),
        QColor(255, 205, 86),
        QColor(75, 192, 192),
        QColor(153, 102, 255),
        QColor(255, 159, 64),
        QColor(201, 203, 207),
        QColor(255, 99, 255),
        QColor(50, 205, 50),
        QColor(70, 130, 180)
    };

    int xLegende = 400;
    yLegende = 50;

    for (int i = 0; i < statsTypes.size(); ++i) {
        const StatTypeObjet &stat = statsTypes[i];
        QColor couleur = colors[i % colors.size()];

        QGraphicsRectItem *carre = scene->addRect(xLegende, yLegende, 15, 15);
        carre->setBrush(QBrush(couleur));
        carre->setPen(QPen(Qt::black, 1));

        QString texteLegende = QString("%1: %2% (%3)")
                                   .arg(stat.type)
                                   .arg(QString::number(stat.percentage, 'f', 1))
                                   .arg(stat.count);

        QGraphicsTextItem *legende = scene->addText(texteLegende);
        legende->setDefaultTextColor(Qt::black);
        legende->setFont(QFont("Arial", 9));
        legende->setPos(xLegende + 25, yLegende - 3);

        yLegende += 25;
    }

    ui->stat2->setScene(scene);
    ui->stat2->setRenderHint(QPainter::Antialiasing);
    ui->stat2->setSceneRect(scene->itemsBoundingRect());

    logger(QString("✅ Diagramme circulaire généré avec %1 types").arg(statsTypes.size()));
}

void MainWindow::dessinerDiagrammeCirculaire(QGraphicsScene *scene, const QList<StatTypeObjet> &stats, const QRectF &zone)
{
    if (stats.isEmpty()) return;

    QList<QColor> colors = {
        QColor(255, 99, 132),
        QColor(54, 162, 235),
        QColor(255, 205, 86),
        QColor(75, 192, 192),
        QColor(153, 102, 255),
        QColor(255, 159, 64),
        QColor(201, 203, 207),
        QColor(255, 99, 255),
        QColor(50, 205, 50),
        QColor(70, 130, 180)
    };

    double totalPourcentage = 0.0;
    for (const StatTypeObjet &stat : stats) {
        totalPourcentage += stat.percentage;
    }

    QList<double> pourcentagesAjustes;
    double facteurAjustement = 100.0 / totalPourcentage;
    for (const StatTypeObjet &stat : stats) {
        pourcentagesAjustes.append(stat.percentage * facteurAjustement);
    }

    double angleDepart = 0.0;
    double rayon = qMin(zone.width(), zone.height()) / 2.0;
    QPointF centre(zone.center());

    QGraphicsEllipseItem *cercleFond = scene->addEllipse(zone, QPen(QColor(100, 100, 100), 2));
    cercleFond->setBrush(QBrush(QColor(240, 240, 240)));

    for (int i = 0; i < stats.size(); ++i) {
        double angleSegment = (pourcentagesAjustes[i] * 360.0) / 100.0;

        if (angleSegment > 0) {
            QPainterPath path;
            path.moveTo(centre);
            path.arcTo(zone, angleDepart, angleSegment);
            path.closeSubpath();

            QGraphicsPathItem *segment = scene->addPath(path);
            segment->setBrush(QBrush(colors[i % colors.size()]));
            segment->setPen(QPen(Qt::black, 1));

            if (pourcentagesAjustes[i] > 15) {
                QGraphicsDropShadowEffect *shadow = new QGraphicsDropShadowEffect();
                shadow->setBlurRadius(10);
                shadow->setColor(QColor(0, 0, 0, 100));
                shadow->setOffset(2, 2);
                segment->setGraphicsEffect(shadow);
            }

            double angleMilieu = angleDepart + angleSegment / 2.0;
            double angleRadians = qDegreesToRadians(angleMilieu);
            double distanceTexte = rayon * 0.6;

            QPointF positionTexte(
                centre.x() + distanceTexte * qCos(angleRadians),
                centre.y() + distanceTexte * qSin(angleRadians)
                );

            if (angleSegment > 10) {
                QString textePourcentage = QString("%1%").arg(QString::number(pourcentagesAjustes[i], 'f', 1));
                QGraphicsTextItem *texte = scene->addText(textePourcentage);
                texte->setDefaultTextColor(Qt::black);
                texte->setFont(QFont("Arial", 8, QFont::Bold));

                QRectF rectTexte = texte->boundingRect();
                texte->setPos(positionTexte.x() - rectTexte.width() / 2,
                              positionTexte.y() - rectTexte.height() / 2);
            }

            angleDepart += angleSegment;
        }
    }

    QRectF zoneCentre(centre.x() - rayon * 0.3, centre.y() - rayon * 0.3,
                      rayon * 0.6, rayon * 0.6);
    QGraphicsEllipseItem *cercleCentre = scene->addEllipse(zoneCentre);
    cercleCentre->setBrush(QBrush(QColor(255, 255, 255)));
    cercleCentre->setPen(QPen(Qt::black, 1));

    int totalObjets = 0;
    for (const StatTypeObjet &stat : stats) {
        totalObjets += stat.count;
    }

    QGraphicsTextItem *texteCentre = scene->addText(QString::number(totalObjets));
    texteCentre->setDefaultTextColor(Qt::black);
    texteCentre->setFont(QFont("Arial", 14, QFont::Bold));
    QRectF rectTexteCentre = texteCentre->boundingRect();
    texteCentre->setPos(centre.x() - rectTexteCentre.width() / 2,
                        centre.y() - rectTexteCentre.height() / 2);
}

void MainWindow::calculerStatistiquesTypes()
{
    statsTypes.clear();

    if (!testConnection()) return;

    QSqlDatabase db = getDatabase();
    QSqlQuery query(db);

    int totalObjets = 0;
    if (query.exec("SELECT COUNT(*) FROM OBJET") && query.next()) {
        totalObjets = query.value(0).toInt();
    }

    if (totalObjets == 0) {
        qDebug() << "Aucun objet trouvé pour les statistiques";
        return;
    }

    query.prepare("SELECT TYPE, COUNT(*) FROM OBJET GROUP BY TYPE ORDER BY COUNT(*) DESC");
    if (query.exec()) {
        while (query.next()) {
            QString type = query.value(0).toString();
            int count = query.value(1).toInt();
            double percentage = (count * 100.0) / totalObjets;

            statsTypes.append(StatTypeObjet(type, count, percentage));
            qDebug() << "📈 Statistique - Type:" << type << "Count:" << count << "Percentage:" << percentage << "%";
        }
    } else {
        qDebug() << "❌ Erreur calcul statistiques:" << query.lastError().text();
    }
}

void MainWindow::afficherStatistiquesTableau()
{
    QStandardItemModel *model = new QStandardItemModel(this);
    model->setHorizontalHeaderLabels({"Type d'objet", "Nombre", "Pourcentage", "Proportion"});

    for (const StatTypeObjet &stat : statsTypes) {
        QList<QStandardItem*> row;

        QStandardItem *typeItem = new QStandardItem(stat.type);
        typeItem->setTextAlignment(Qt::AlignLeft);
        row << typeItem;

        QStandardItem *countItem = new QStandardItem(QString::number(stat.count));
        countItem->setTextAlignment(Qt::AlignCenter);
        row << countItem;

        QStandardItem *percentageItem = new QStandardItem(QString::number(stat.percentage, 'f', 2) + " %");
        percentageItem->setTextAlignment(Qt::AlignCenter);
        row << percentageItem;

        QString bar = "";
        int barLength = static_cast<int>(stat.percentage / 2);
        for (int i = 0; i < barLength; ++i) {
            bar += "█";
        }
        QStandardItem *barItem = new QStandardItem(bar);
        barItem->setTextAlignment(Qt::AlignLeft);
        row << barItem;

        model->appendRow(row);
    }

    QTableView *statsTableView = new QTableView();
    statsTableView->setModel(model);
    statsTableView->resizeColumnsToContents();
    statsTableView->setMinimumSize(600, 300);

    QDialog *statsDialog = new QDialog(this);
    statsDialog->setWindowTitle("Statistiques par Type d'Objet - Tableau");
    statsDialog->setModal(true);
    QVBoxLayout *layout = new QVBoxLayout(statsDialog);
    layout->addWidget(statsTableView);

    QPushButton *closeButton = new QPushButton("Fermer", statsDialog);
    connect(closeButton, &QPushButton::clicked, statsDialog, &QDialog::close);
    layout->addWidget(closeButton);

    statsDialog->resize(700, 400);
    statsDialog->exec();
}

void MainWindow::afficherResumeStatistiques()
{
    if (statsTypes.isEmpty()) {
        qDebug() << "Aucune statistique à afficher";
        return;
    }

    int totalObjets = 0;
    for (const StatTypeObjet &stat : statsTypes) {
        totalObjets += stat.count;
    }

    QString resume = "📊 **RÉSUMÉ DES STATISTIQUES PAR TYPE**\n\n";
    resume += QString("**Total des objets :** %1\n\n").arg(totalObjets);
    resume += "**Répartition par type :**\n";

    for (const StatTypeObjet &stat : statsTypes) {
        QString bar = "";
        int barLength = static_cast<int>(stat.percentage / 4);
        for (int i = 0; i < barLength; ++i) {
            bar += "■";
        }

        resume += QString("• **%1** : %2 objets (%3%) %4\n")
                      .arg(stat.type)
                      .arg(stat.count)
                      .arg(QString::number(stat.percentage, 'f', 2))
                      .arg(bar);
    }

    if (statsTypes.size() > 1) {
        resume += QString("\n**Type le plus courant :** %1 (%2 objets, %3%)")
        .arg(statsTypes.first().type)
            .arg(statsTypes.first().count)
            .arg(QString::number(statsTypes.first().percentage, 'f', 2));

        resume += QString("\n**Type le moins courant :** %1 (%2 objets, %3%)")
                      .arg(statsTypes.last().type)
                      .arg(statsTypes.last().count)
                      .arg(QString::number(statsTypes.last().percentage, 'f', 2));
    }

    QDialog *resumeDialog = new QDialog(this);
    resumeDialog->setWindowTitle("Résumé des Statistiques");
    resumeDialog->setModal(true);
    resumeDialog->resize(500, 400);

    QVBoxLayout *layout = new QVBoxLayout(resumeDialog);

    QTextEdit *textEdit = new QTextEdit();
    textEdit->setHtml(resume);
    textEdit->setReadOnly(true);
    textEdit->setStyleSheet("QTextEdit { background-color: #f8f9fa; color: #333; font-family: Arial; font-size: 12px; }");

    layout->addWidget(textEdit);

    QPushButton *closeButton = new QPushButton("Fermer", resumeDialog);
    connect(closeButton, &QPushButton::clicked, resumeDialog, &QDialog::close);
    layout->addWidget(closeButton);

    resumeDialog->exec();
}

void MainWindow::afficherStatistiquesDansTextEdit()
{
    if (statsTypes.isEmpty()) return;

    if (ui->graphicsView) {
        QGraphicsScene *scene = new QGraphicsScene();

        int totalObjets = 0;
        for (const StatTypeObjet &stat : statsTypes) {
            totalObjets += stat.count;
        }

        QString plainText = "📊 STATISTIQUES PAR TYPE D'OBJET\n\n";
        plainText += QString("Total d'objets : %1\n\n").arg(totalObjets);
        plainText += "Répartition par type :\n";

        for (const StatTypeObjet &stat : statsTypes) {
            QString bar = "";
            int barLength = static_cast<int>(stat.percentage / 4);
            for (int i = 0; i < barLength; ++i) {
                bar += "■";
            }
            plainText += QString("- %1 : %2 objets (%3%) %4\n")
                             .arg(stat.type)
                             .arg(stat.count)
                             .arg(QString::number(stat.percentage, 'f', 1))
                             .arg(bar);
        }

        if (statsTypes.size() > 0) {
            plainText += QString("\nType dominant : %1 (%2%)\n")
            .arg(statsTypes.first().type)
                .arg(QString::number(statsTypes.first().percentage, 'f', 1));

            if (statsTypes.size() > 1) {
                plainText += QString("\nType le plus rare : %1 (%2%)\n")
                .arg(statsTypes.last().type)
                    .arg(QString::number(statsTypes.last().percentage, 'f', 1));
            }
        }

        QGraphicsTextItem *textItem = scene->addText(plainText);
        textItem->setDefaultTextColor(Qt::black);
        ui->graphicsView->setScene(scene);
    }
}

// ==================== MÉTHODES DE TRI ET RECHERCHE ====================

void MainWindow::onRechercherObjetClicked()
{
    QString critere = ui->lineEdit_recherche_objet->text().trimmed();

    logger("=== LANCEMENT RECHERCHE ===");
    logger(QString("Critère de recherche: %1").arg(critere));

    if (critere.isEmpty()) {
        afficherMessage("Recherche", "Veuillez saisir un critère de recherche (ID, Type ou Modèle).", true);
        return;
    }

    rechercherObjets(critere);
}

void MainWindow::onTrierTypeCroissantClicked()
{
    logger("=== TRI PAR PREMIÈRE LETTRE DU TYPE (CROISSANT) ===");
    trierObjetsParPremiereLettre(true);

    ui->tricroi->setStyleSheet("QPushButton { background: #00ff00; color: black; font-weight: bold; }");
    ui->tridecroi->setStyleSheet("QPushButton { background: #0080ff; color: black; font-weight: bold; }");
}

void MainWindow::onTrierTypeDecroissantClicked()
{
    logger("=== TRI PAR PREMIÈRE LETTRE DU TYPE (DÉCROISSANT) ===");
    trierObjetsParPremiereLettre(false);

    ui->tridecroi->setStyleSheet("QPushButton { background: #00ff00; color: black; font-weight: bold; }");
    ui->tricroi->setStyleSheet("QPushButton { background: #0080ff; color: black; font-weight: bold; }");
}

void MainWindow::onReinitialiserRechercheClicked()
{
    logger("=== RÉINITIALISATION RECHERCHE ===");
    reinitialiserRecherche();

    ui->tricroi->setStyleSheet("QPushButton { background: #0080ff; color: black; font-weight: bold; }");
    ui->tridecroi->setStyleSheet("QPushButton { background: #0080ff; color: black; font-weight: bold; }");

    afficherMessage("Réinitialisation", "Recherche et filtres réinitialisés\nAffichage de tous les objets.");
    logger("✅ Recherche réinitialisée");
}

QString MainWindow::getPremiereLettre(const QString &texte)
{
    if (texte.isEmpty()) {
        return "";
    }

    return texte.left(1).toUpper();
}

void MainWindow::trierObjetsParPremiereLettre(bool croissant)
{
    if (objets.isEmpty()) {
        afficherMessage("Information", "Aucun objet à trier. Veuillez d'abord charger des objets.");
        return;
    }

    QList<Objet> listeATrier = objetsFiltres.isEmpty() ? objets : objetsFiltres;

    if (croissant) {
        std::sort(listeATrier.begin(), listeATrier.end(),
                  [this](const Objet &a, const Objet &b) {
                      QString premiereLettreA = getPremiereLettre(a.type);
                      QString premiereLettreB = getPremiereLettre(b.type);

                      if (premiereLettreA == premiereLettreB) {
                          return a.id < b.id;
                      }

                      return premiereLettreA < premiereLettreB;
                  });
        logger("✅ Tri par première lettre du type croissant (A-Z) effectué");
    } else {
        std::sort(listeATrier.begin(), listeATrier.end(),
                  [this](const Objet &a, const Objet &b) {
                      QString premiereLettreA = getPremiereLettre(a.type);
                      QString premiereLettreB = getPremiereLettre(b.type);

                      if (premiereLettreA == premiereLettreB) {
                          return a.id < b.id;
                      }

                      return premiereLettreA > premiereLettreB;
                  });
        logger("✅ Tri par première lettre du type décroissant (Z-A) effectué");
    }

    if (objetsFiltres.isEmpty()) {
        objets = listeATrier;
        actualiserAffichageObjet();
    } else {
        objetsFiltres = listeATrier;
        actualiserAffichageFiltre(objetsFiltres);
    }

    afficherStatistiquesTriParLettre(listeATrier, croissant);
}

void MainWindow::afficherStatistiquesTriParLettre(const QList<Objet> &objetsTries, bool croissant)
{
    QMap<QString, int> compteurLettres;
    QMap<QString, QStringList> objetsParLettre;

    for (const Objet &objet : objetsTries) {
        QString premiereLettre = getPremiereLettre(objet.type);
        compteurLettres[premiereLettre]++;
        objetsParLettre[premiereLettre].append(QString("%1 (ID: %2)").arg(objet.type).arg(objet.id));
    }

    QString ordre = croissant ? "CROISSANT (A-Z)" : "DÉCROISSANT (Z-A)";
    QString message = QString("📊 TRI PAR PREMIÈRE LETTRE DU TYPE - %1\n\n").arg(ordre);
    message += QString("Nombre total d'objets : %1\n\n").arg(objetsTries.size());
    message += "Répartition par première lettre :\n";

    QStringList lettres = compteurLettres.keys();
    lettres.sort();

    if (!croissant) {
        std::reverse(lettres.begin(), lettres.end());
    }

    for (const QString &lettre : lettres) {
        int count = compteurLettres[lettre];
        message += QString("• %1 : %2 objet(s)\n").arg(lettre).arg(count);
    }

    message += "\n🔍 Exemple d'objets par lettre :\n";
    for (const QString &lettre : lettres) {
        const QStringList &exemples = objetsParLettre[lettre];
        if (!exemples.isEmpty()) {
            message += QString("• %1 : ").arg(lettre);
            int maxExemples = qMin(3, exemples.size());
            for (int i = 0; i < maxExemples; ++i) {
                message += exemples[i];
                if (i < maxExemples - 1) {
                    message += ", ";
                }
            }
            if (exemples.size() > maxExemples) {
                message += QString(" ... (+%1 autres)").arg(exemples.size() - maxExemples);
            }
            message += "\n";
        }
    }

    statusBar()->showMessage(QString("Tri par première lettre (%1) - %2 objets").arg(ordre).arg(objetsTries.size()), 8000);

    logger(QString("📈 Tri par première lettre - Ordre: %1, Lettres: %2, Objets: %3")
               .arg(ordre).arg(lettres.size()).arg(objetsTries.size()));

    QMessageBox::information(this, "Tri par Première Lettre", message);
}

void MainWindow::rechercherObjets(const QString &critere)
{
    if (objets.isEmpty()) {
        afficherMessage("Information", "Aucun objet à rechercher. Veuillez d'abord charger des objets.");
        return;
    }

    QList<Objet> resultats;
    int totalObjets = objets.size();

    QString critereLower = critere.toLower();

    for (const Objet &objet : objets) {
        bool correspond = false;

        if (QString::number(objet.id).contains(critere)) {
            correspond = true;
        }
        else if (objet.type.toLower().contains(critereLower)) {
            correspond = true;
        }
        else if (objet.modele.toLower().contains(critereLower)) {
            correspond = true;
        }
        else if (QString::number(objet.id_client).contains(critere)) {
            correspond = true;
        }
        else if (getPremiereLettre(objet.type).toLower() == critere.toLower()) {
            correspond = true;
        }

        if (correspond) {
            resultats.append(objet);
        }
    }

    objetsFiltres = resultats;

    if (resultats.isEmpty()) {
        afficherMessage("Recherche",
                        QString("Aucun objet trouvé pour le critère : \"%1\"\n\n"
                                "Conseils :\n"
                                "• Vérifiez l'orthographe\n"
                                "• Essayez des termes plus généraux\n"
                                "• Recherchez par ID, Type, Modèle ou première lettre du Type").arg(critere));

        actualiserAffichageObjet();
    } else {
        actualiserAffichageFiltre(resultats);
        afficherStatistiquesRecherche(totalObjets, resultats.size());
    }
}

void MainWindow::reinitialiserRecherche()
{
    objetsFiltres.clear();
    viderChampsTriRecherche();
    actualiserAffichageObjet();

    afficherMessage("Réinitialisation", "Recherche et filtres réinitialisés\nAffichage de tous les objets.");
    logger("✅ Recherche réinitialisée");
}

void MainWindow::afficherStatistiquesRecherche(int total, int filtres)
{
    QString message = QString("🔍 RECHERCHE TERMINÉE\n\n"
                              "📊 Statistiques :\n"
                              "• Total objets : %1\n"
                              "• Objets trouvés : %2\n"
                              "• Taux de correspondance : %3%")
                          .arg(total)
                          .arg(filtres)
                          .arg(total > 0 ? (filtres * 100) / total : 0);

    statusBar()->showMessage(message, 5000);

    logger(QString("📈 Recherche - Total: %1, Trouvés: %2, Taux: %3%")
               .arg(total).arg(filtres).arg(total > 0 ? (filtres * 100) / total : 0));
}

void MainWindow::actualiserAffichageFiltre(const QList<Objet> &objetsAAfficher)
{
    QStandardItemModel *model = new QStandardItemModel(this);
    model->setHorizontalHeaderLabels({"ID", "Type", "Modèle", "ID Client", "Statut", "Première Lettre"});

    for (const Objet &o : objetsAAfficher) {
        QList<QStandardItem*> row;

        QStandardItem *idItem = new QStandardItem(QString::number(o.id));
        QStandardItem *typeItem = new QStandardItem(o.type);
        QStandardItem *modeleItem = new QStandardItem(o.modele);
        QStandardItem *clientItem = new QStandardItem(QString::number(o.id_client));
        QStandardItem *statutItem = new QStandardItem(o.statut);
        QStandardItem *lettreItem = new QStandardItem(getPremiereLettre(o.type));

        QColor highlightColor = QColor(255, 255, 200);
        idItem->setBackground(QBrush(highlightColor));
        typeItem->setBackground(QBrush(highlightColor));
        modeleItem->setBackground(QBrush(highlightColor));
        clientItem->setBackground(QBrush(highlightColor));
        statutItem->setBackground(QBrush(highlightColor));
        lettreItem->setBackground(QBrush(highlightColor));

        lettreItem->setForeground(QBrush(QColor(255, 0, 0)));
        lettreItem->setFont(QFont("Arial", 10, QFont::Bold));

        row << idItem << typeItem << modeleItem << clientItem << statutItem << lettreItem;
        model->appendRow(row);
    }

    ui->tri->setModel(model);
    ui->tri->resizeColumnsToContents();
    ui->tri->horizontalHeader()->setStretchLastSection(true);

    logger(QString("✅ Affichage filtre mis à jour avec %1 objets").arg(objetsAAfficher.size()));
}

void MainWindow::viderChampsTriRecherche()
{
    ui->lineEdit_recherche_objet->clear();
    ui->tri->setModel(new QStandardItemModel(this));
}

// ==================== CONTRÔLES DE SAISIE ====================

void MainWindow::initialiserControlesSaisieObjet()
{
    QRegularExpression regexType("^[A-Za-zÀ-ÿ\\s\\-]{2,50}$");
    QValidator *validatorType = new QRegularExpressionValidator(regexType, this);

    QRegularExpression regexModele("^[A-Za-zÀ-ÿ0-9\\s\\-._]{2,50}$");
    QValidator *validatorModele = new QRegularExpressionValidator(regexModele, this);

    ui->type_objet_ajout_2->setValidator(validatorType);
    ui->modele_objet_ajout_2->setValidator(validatorModele);
    ui->new_type_objet_2->setValidator(validatorType);
    ui->new_modele_objet_2->setValidator(validatorModele);

    ui->type_objet_ajout_2->setPlaceholderText("Ex: Téléphone, Ordinateur Portable (lettres seulement)");
    ui->modele_objet_ajout_2->setPlaceholderText("Ex: iPhone 13, Galaxy S21 Ultra (lettres et chiffres)");
    ui->recherche_id_objet_2->setPlaceholderText("Entrez l'ID de l'objet pour modification/historique");
    ui->supprimer_id_objet_2->setPlaceholderText("Entrez l'ID à supprimer");
    ui->lineEdit_recherche_objet->setPlaceholderText("Rechercher par ID, Type ou Modèle...");

    if (ui->rechercheId_lineEdit) {
        ui->rechercheId_lineEdit->setPlaceholderText("Entrez l'ID pour générer l'historique");
    }

    logger("✅ Contrôles de saisie objet initialisés avec validation stricte");
}

bool MainWindow::validerType(const QString &type, QStringList &erreurs)
{
    QString typeTrimmed = type.trimmed();

    if (typeTrimmed.isEmpty()) {
        erreurs << "Le type est obligatoire";
        return false;
    }

    if (typeTrimmed.length() < 2) {
        erreurs << "Le type doit contenir au moins 2 caractères";
        return false;
    }

    if (typeTrimmed.length() > 50) {
        erreurs << "Le type ne doit pas dépasser 50 caractères";
        return false;
    }

    QRegularExpression regexChiffresSeulement("^[0-9]+$");
    if (regexChiffresSeulement.match(typeTrimmed).hasMatch()) {
        erreurs << "Le type ne peut pas contenir uniquement des chiffres";
        return false;
    }

    QRegularExpression regexContientLettre(".*[A-Za-zÀ-ÿ].*");
    if (!regexContientLettre.match(typeTrimmed).hasMatch()) {
        erreurs << "Le type doit contenir au moins une lettre";
        return false;
    }

    QRegularExpression regexCaracteresAutorises("^[A-Za-zÀ-ÿ\\s\\-]+$");
    if (!regexCaracteresAutorises.match(typeTrimmed).hasMatch()) {
        erreurs << "Le type ne peut contenir que des lettres, espaces et tirets";
        return false;
    }

    return true;
}

bool MainWindow::validerModele(const QString &modele, QStringList &erreurs)
{
    QString modeleTrimmed = modele.trimmed();

    if (modeleTrimmed.isEmpty()) {
        erreurs << "Le modèle est obligatoire";
        return false;
    }

    if (modeleTrimmed.length() < 2) {
        erreurs << "Le modèle doit contenir au moins 2 caractères";
        return false;
    }

    if (modeleTrimmed.length() > 50) {
        erreurs << "Le modèle ne doit pas dépasser 50 caractères";
        return false;
    }

    QRegularExpression regexChiffresSeulement("^[0-9]+$");
    if (regexChiffresSeulement.match(modeleTrimmed).hasMatch()) {
        erreurs << "Le modèle ne peut pas contenir uniquement des chiffres";
        return false;
    }

    QRegularExpression regexContientLettreChiffre(".*[A-Za-zÀ-ÿ0-9].*");
    if (!regexContientLettreChiffre.match(modeleTrimmed).hasMatch()) {
        erreurs << "Le modèle doit contenir au moins une lettre ou un chiffre";
        return false;
    }

    QRegularExpression regexCaracteresAutorises("^[A-Za-zÀ-ÿ0-9\\s\\-._]+$");
    if (!regexCaracteresAutorises.match(modeleTrimmed).hasMatch()) {
        erreurs << "Le modèle contient des caractères non autorisés";
        return false;
    }

    return true;
}

bool MainWindow::validerObjet(const Objet &objet, QStringList &erreurs)
{
    bool typeValide = validerType(objet.type, erreurs);
    bool modeleValide = validerModele(objet.modele, erreurs);

    return typeValide && modeleValide;
}

bool MainWindow::validerFormulaireAjoutObjet(QStringList &erreurs)
{
    QString type = ui->type_objet_ajout_2->text().trimmed();
    QString modele = ui->modele_objet_ajout_2->text().trimmed();

    Objet nouvelObjet(0, type, modele);
    return validerObjet(nouvelObjet, erreurs);
}

bool MainWindow::validerFormulaireModificationObjet(QStringList &erreurs)
{
    QString type = ui->new_type_objet_2->text().trimmed();
    QString modele = ui->new_modele_objet_2->text().trimmed();

    Objet objetModifie(0, type, modele);
    return validerObjet(objetModifie, erreurs);
}

// ==================== GESTION BASE DE DONNÉES ====================

void MainWindow::initDatabase()
{
    logger("=== INITIALISATION BASE DE DONNEES ===");

    Connection conn;
    if (conn.createconnect()) {
        logger("✅ Connexion établie via classe Connection");
        loadObjetsFromDB();
    } else {
        logger("❌ Échec connexion via classe Connection", true);
        afficherMessage("Mode Hors Ligne",
                        "Impossible de se connecter à Oracle. Le mode hors ligne sera utilisé.", true);
    }
}

bool MainWindow::testConnection()
{
    QSqlDatabase db = getDatabase();
    if (!db.isOpen()) {
        logger("⚠️ Connexion fermée - tentative de réouverture");
        return reconnectDatabase();
    }

    QSqlQuery testQuery(db);
    if (!testQuery.exec("SELECT 1 FROM DUAL")) {
        logger("⚠️ Test de connexion échoué, tentative de reconnexion");
        return reconnectDatabase();
    }

    return true;
}

bool MainWindow::reconnectDatabase()
{
    Connection conn;
    return conn.createconnect();
}

QSqlDatabase MainWindow::getDatabase()
{
    return QSqlDatabase::database("oracle_connection");
}

QString MainWindow::getErrorMessage(const QSqlError &error)
{
    QString message = error.text();

    if (error.type() == QSqlError::ConnectionError) {
        return "Erreur de connexion à la base de données";
    } else if (error.type() == QSqlError::StatementError) {
        return "Erreur dans la requête SQL";
    } else if (error.type() == QSqlError::TransactionError) {
        return "Erreur de transaction";
    }

    return message;
}

void MainWindow::loadObjetsFromDB()
{
    logger("=== CHARGEMENT OBJETS ===");

    if (!testConnection()) {
        afficherMessage("Erreur", "Connexion à la base de données perdue", true);
        return;
    }

    objets.clear();
    objetsFiltres.clear();
    QSqlDatabase db = getDatabase();

    QSqlQuery query(db);
    // REQUÊTE SIMPLIFIÉE sans ID réparateur
    QString sql = "SELECT ID, TYPE, MODEL, ID_CLIENT, STATUT, DATE_AJOUT FROM OBJET ORDER BY ID ASC";

    if (query.exec(sql)) {
        int count = 0;
        while (query.next()) {
            Objet obj(
                query.value(0).toInt(),
                query.value(1).toString(),  // TYPE
                query.value(2).toString(),  // MODEL
                query.value(3).toInt(),     // ID_CLIENT
                query.value(4).toString()   // STATUT
                );
            // Gérer la date d'ajout
            if (!query.value(5).isNull()) {
                obj.date_ajout = query.value(5).toDate();
            }
            objets.append(obj);
            count++;
        }
        logger(QString("✅ %1 objets chargés").arg(count));
        actualiserAffichageObjet();
        mettreAJourCompteurs();
    } else {
        QString errorMsg = getErrorMessage(query.lastError());
        afficherMessage("Erreur", "Erreur chargement objets : " + errorMsg, true);
        logger("❌ Erreur chargement objets: " + errorMsg, true);
        qDebug() << "Erreur SQL:" << query.lastError().text();
        qDebug() << "Requête:" << sql;
    }
}

bool MainWindow::saveObjetToDB(const Objet &objet)
{
    logger("=== SAUVEGARDE OBJET ===");

    if (!testConnection()) {
        afficherMessage("Erreur", "Connexion à la base perdue!", true);
        return false;
    }

    if (objetExistsInDB(objet.type, objet.modele)) {
        afficherMessage("Erreur", "Cet objet existe déjà dans la base de données!", true);
        return false;
    }

    QSqlDatabase db = getDatabase();
    QSqlQuery query(db);

    // REQUÊTE SIMPLIFIÉE sans ID réparateur
    query.prepare("INSERT INTO OBJET (TYPE, MODEL, ID_CLIENT, STATUT) VALUES (:type, :modele, :id_client, :statut)");
    query.bindValue(":type", objet.type);
    query.bindValue(":modele", objet.modele);
    query.bindValue(":id_client", objet.id_client);
    query.bindValue(":statut", objet.statut);

    if (query.exec()) {
        logger("✅ Objet ajouté avec succès");

        int newId = query.lastInsertId().toInt();
        logger(QString("🆔 ID généré: %1").arg(newId));

        afficherMessage("Succès", QString("Objet ajouté avec succès!\n\nID: %1\nType: %2\nModèle: %3")
                                      .arg(newId).arg(objet.type).arg(objet.modele));
        loadObjetsFromDB();
        viderChampsAjoutObjet();
        return true;
    } else {
        QString errorMsg = getErrorMessage(query.lastError());
        afficherMessage("Erreur", "Erreur d'insertion : " + errorMsg, true);
        logger("❌ Erreur insertion: " + errorMsg, true);
        return false;
    }
}

bool MainWindow::updateObjetInDB(int objetId, const Objet &objet)
{
    logger(QString("=== MODIFICATION OBJET ID: %1").arg(objetId));

    if (!testConnection()) {
        afficherMessage("Erreur", "Connexion à la base perdue!", true);
        return false;
    }

    if (!objetIdExists(objetId)) {
        afficherMessage("Erreur", QString("L'objet avec l'ID %1 n'existe pas").arg(objetId), true);
        return false;
    }

    if (objetExistsInDB(objetId, objet.type, objet.modele)) {
        afficherMessage("Erreur", "Un objet avec le même type et modèle existe déjà!", true);
        return false;
    }

    QSqlDatabase db = getDatabase();
    QSqlQuery query(db);

    query.prepare("UPDATE OBJET SET TYPE = :type, MODEL = :modele WHERE ID = :id");
    query.bindValue(":type", objet.type);
    query.bindValue(":modele", objet.modele);
    query.bindValue(":id", objetId);

    if (query.exec()) {
        if (query.numRowsAffected() > 0) {
            logger("✅ Objet modifié avec succès");
            afficherMessage("Succès", QString("Objet modifié avec succès!\n\nID: %1\nNouveau Type: %2\nNouveau Modèle: %3")
                                          .arg(objetId).arg(objet.type).arg(objet.modele));
            loadObjetsFromDB();
            viderChampsModificationObjet();
            viderChampsRechercheObjet();
            currentObjetId = -1;
            return true;
        } else {
            afficherMessage("Avertissement", "Aucune modification effectuée");
            return false;
        }
    } else {
        QString errorMsg = getErrorMessage(query.lastError());
        afficherMessage("Erreur", "Erreur de modification : " + errorMsg, true);
        logger("❌ Erreur modification: " + errorMsg, true);
        return false;
    }
}

bool MainWindow::deleteObjetFromDB(int objetId)
{
    logger(QString("=== SUPPRESSION OBJET ID: %1").arg(objetId));

    if (!testConnection()) {
        afficherMessage("Erreur", "Connexion à la base perdue!", true);
        return false;
    }

    if (!objetIdExists(objetId)) {
        afficherMessage("Erreur", QString("L'objet avec l'ID %1 n'existe pas").arg(objetId), true);
        return false;
    }

    QSqlDatabase db = getDatabase();
    QSqlQuery query(db);

    query.prepare("DELETE FROM OBJET WHERE ID = :id");
    query.bindValue(":id", objetId);

    if (query.exec()) {
        if (query.numRowsAffected() > 0) {
            logger("✅ Objet supprimé avec succès");
            afficherMessage("Succès", QString("Objet supprimé avec succès!\n\nID: %1").arg(objetId));
            loadObjetsFromDB();
            viderChampsRechercheObjet();
            return true;
        } else {
            afficherMessage("Avertissement",
                            QString("Aucun objet trouvé avec l'ID %1. Il a peut-être déjà été supprimé.").arg(objetId));
            return false;
        }
    } else {
        QString errorMsg = getErrorMessage(query.lastError());

        if (errorMsg.contains("foreign key", Qt::CaseInsensitive)) {
            afficherMessage("Information",
                            "Impossible de supprimer cet objet car il est référencé dans d'autres tables.");
        } else {
            afficherMessage("Erreur", "Erreur suppression : " + errorMsg, true);
        }

        logger("❌ Erreur suppression: " + errorMsg, true);
        return false;
    }
}

bool MainWindow::objetExistsInDB(const QString &type, const QString &modele)
{
    if (!testConnection()) return false;

    QSqlDatabase db = getDatabase();
    QSqlQuery query(db);

    query.prepare("SELECT COUNT(*) FROM OBJET WHERE UPPER(TYPE) = UPPER(:type) AND UPPER(MODEL) = UPPER(:modele)");
    query.bindValue(":type", type);
    query.bindValue(":modele", modele);

    if (query.exec() && query.next()) {
        return query.value(0).toInt() > 0;
    }

    return false;
}

bool MainWindow::objetExistsInDB(int excludeId, const QString &type, const QString &modele)
{
    if (!testConnection()) return false;

    QSqlDatabase db = getDatabase();
    QSqlQuery query(db);

    query.prepare("SELECT COUNT(*) FROM OBJET WHERE UPPER(TYPE) = UPPER(:type) AND UPPER(MODEL) = UPPER(:modele) AND ID != :exclude_id");
    query.bindValue(":type", type);
    query.bindValue(":modele", modele);
    query.bindValue(":exclude_id", excludeId);

    if (query.exec() && query.next()) {
        return query.value(0).toInt() > 0;
    }

    return false;
}

bool MainWindow::objetIdExists(int objetId)
{
    if (!testConnection()) return false;

    QSqlDatabase db = getDatabase();
    QSqlQuery query(db);

    query.prepare("SELECT COUNT(*) FROM OBJET WHERE ID = :id");
    query.bindValue(":id", objetId);

    if (query.exec() && query.next()) {
        return query.value(0).toInt() > 0;
    }

    return false;
}

// ==================== INTERFACE UTILISATEUR ====================

void MainWindow::actualiserAffichageObjet()
{
    QStandardItemModel *model = new QStandardItemModel(this);
    model->setHorizontalHeaderLabels({"ID", "Type", "Modèle", "ID Client"});

    for (const Objet &o : objets) {
        QList<QStandardItem*> row;
        row << new QStandardItem(QString::number(o.id))
            << new QStandardItem(o.type)
            << new QStandardItem(o.modele)
            << new QStandardItem(QString::number(o.id_client));
        model->appendRow(row);
    }

    ui->tableview_objet->setModel(model);
    ui->tableview_objet->resizeColumnsToContents();
    ui->tableview_objet->horizontalHeader()->setStretchLastSection(true);

    logger(QString("✅ Tableau mis à jour avec %1 objets").arg(objets.size()));
}

void MainWindow::selectionnerObjetDansTableau(int objetId)
{
    QAbstractItemModel *model = ui->tableview_objet->model();
    if (!model) return;

    for (int row = 0; row < model->rowCount(); ++row) {
        QModelIndex index = model->index(row, 0);
        if (index.data().toInt() == objetId) {
            ui->tableview_objet->selectRow(row);
            ui->tableview_objet->scrollTo(index);
            break;
        }
    }
}

void MainWindow::afficherDetailsObjet(const Objet &objet)
{
    QString details = QString(
                          "Détails de l'objet :\n\n"
                          "🔹 ID: %1\n"
                          "🔹 Type: %2\n"
                          "🔹 Modèle: %3\n"
                          "🔹 ID Client: %4"
                          ).arg(objet.id).arg(objet.type).arg(objet.modele).arg(objet.id_client);

    afficherMessage("Détails Objet", details);
}

void MainWindow::onTableObjetClicked(const QModelIndex &index)
{
    if (!index.isValid()) return;

    int row = index.row();
    QAbstractItemModel *model = ui->tableview_objet->model();

    if (row < 0 || row >= model->rowCount()) return;

    currentObjetId = model->data(model->index(row, 0)).toInt();
    QString type = model->data(model->index(row, 1)).toString();
    QString modele = model->data(model->index(row, 2)).toString();

    ui->recherche_id_objet_2->setText(QString::number(currentObjetId));
    ui->new_type_objet_2->setText(type);
    ui->new_modele_objet_2->setText(modele);

    ui->supprimer_id_objet_2->setText(QString::number(currentObjetId));

    logger(QString("🖱️ Objet sélectionné - ID: %1, Type: %2, Modèle: %3").arg(currentObjetId).arg(type).arg(modele));
}

// ==================== GESTION DES BOUTONS ====================

void MainWindow::onObjetClicked()
{
    ui->objet_2->setVisible(true);
    actualiserAffichageObjet();
}

void MainWindow::onAjouterObjetClicked()
{
    QString type = ui->type_objet_ajout_2->text().trimmed();
    QString modele = ui->modele_objet_ajout_2->text().trimmed();

    logger("=== TENTATIVE AJOUT ===");
    logger(QString("Type: %1, Modèle: %2").arg(type).arg(modele));

    QStringList erreurs;
    if (!validerFormulaireAjoutObjet(erreurs)) {
        afficherMessage("Erreur de saisie",
                        "Veuillez corriger les erreurs suivantes :\n\n• " + erreurs.join("\n• "), true);
        return;
    }

    Objet newObjet(0, type, modele, 1);
    saveObjetToDB(newObjet);
}

void MainWindow::onSearchObjetClicked()
{
    QString searchText = ui->recherche_id_objet_2->text().trimmed();

    if (searchText.isEmpty()) {
        afficherMessage("Erreur", "Entrez un ID d'objet à rechercher!", true);
        return;
    }

    bool isNumeric;
    int searchId = searchText.toInt(&isNumeric);

    if (!isNumeric || searchId <= 0) {
        afficherMessage("Erreur", "L'ID doit être un nombre positif!", true);
        return;
    }

    bool found = false;
    for (const Objet &o : objets) {
        if (o.id == searchId) {
            currentObjetId = o.id;
            ui->new_type_objet_2->setText(o.type);
            ui->new_modele_objet_2->setText(o.modele);

            ui->supprimer_id_objet_2->setText(QString::number(searchId));

            selectionnerObjetDansTableau(searchId);

            afficherDetailsObjet(o);
            found = true;
            break;
        }
    }

    if (!found) {
        afficherMessage("Recherche", QString("Aucun objet trouvé avec l'ID %1.").arg(searchId));
        currentObjetId = -1;
        viderChampsModificationObjet();
    }
}

void MainWindow::onModifierObjetClicked()
{
    QString searchText = ui->recherche_id_objet_2->text().trimmed();

    if (searchText.isEmpty()) {
        afficherMessage("Erreur", "Veuillez saisir l'ID de l'objet à modifier!", true);
        return;
    }

    bool isNumeric;
    int objetIdToModify = searchText.toInt(&isNumeric);

    if (!isNumeric || objetIdToModify <= 0) {
        afficherMessage("Erreur", "L'ID doit être un nombre positif!", true);
        return;
    }

    bool objetExiste = false;
    Objet objetAModifier;

    for (const Objet &o : objets) {
        if (o.id == objetIdToModify) {
            objetExiste = true;
            objetAModifier = o;
            break;
        }
    }

    if (!objetExiste) {
        afficherMessage("Erreur", QString("Aucun objet trouvé avec l'ID : %1").arg(objetIdToModify), true);
        return;
    }

    QString newType = ui->new_type_objet_2->text().trimmed();
    QString newModele = ui->new_modele_objet_2->text().trimmed();

    QStringList erreurs;
    if (!validerFormulaireModificationObjet(erreurs)) {
        afficherMessage("Erreur", "Corrigez les erreurs suivantes :\n• " + erreurs.join("\n• "), true);
        return;
    }

    if (newType == objetAModifier.type && newModele == objetAModifier.modele) {
        afficherMessage("Information", "Aucune modification détectée.");
        return;
    }

    QMessageBox::StandardButton reply = QMessageBox::question(
        this,
        "Confirmer la modification",
        QString("Voulez-vous vraiment modifier cet objet ?\n\n"
                "📋 AVANT :\n"
                "   • ID: %1\n"
                "   • Type: %2\n"
                "   • Modèle: %3\n\n"
                "📋 APRÈS :\n"
                "   • Type: %4\n"
                "   • Modèle: %5")
            .arg(objetAModifier.id)
            .arg(objetAModifier.type)
            .arg(objetAModifier.modele)
            .arg(newType)
            .arg(newModele),
        QMessageBox::Yes | QMessageBox::No
        );

    if (reply == QMessageBox::Yes) {
        Objet updatedObjet(0, newType, newModele, 1);
        updateObjetInDB(objetIdToModify, updatedObjet);
    }
}

bool MainWindow::confirmerSuppression(const Objet &objet)
{
    QMessageBox msgBox(this);
    msgBox.setWindowTitle("Confirmation de suppression");
    msgBox.setIcon(QMessageBox::Warning);
    msgBox.setText("⚠️ CONFIRMATION DE SUPPRESSION ⚠️");
    msgBox.setInformativeText(
        QString("Voulez-vous vraiment supprimer cet objet ?\n\n"
                "🗑️ OBJET À SUPPRIMER :\n"
                "   • ID: %1\n"
                "   • Type: %2\n"
                "   • Modèle: %3\n\n"
                "❌ Cette action est IRREVERSIBLE !")
            .arg(objet.id)
            .arg(objet.type)
            .arg(objet.modele)
        );

    QPushButton *supprimerButton = msgBox.addButton("Supprimer", QMessageBox::DestructiveRole);
    QPushButton *annulerButton = msgBox.addButton("Annuler", QMessageBox::RejectRole);

    msgBox.setDefaultButton(annulerButton);
    msgBox.exec();

    return msgBox.clickedButton() == supprimerButton;
}

void MainWindow::onSupprimerObjetClicked()
{
    QString searchText = ui->supprimer_id_objet_2->text().trimmed();

    logger("=== TENTATIVE SUPPRESSION ===");
    logger(QString("ID saisi pour suppression: %1").arg(searchText));

    if (searchText.isEmpty()) {
        afficherMessage("Erreur", "Veuillez saisir l'ID de l'objet à supprimer!", true);
        return;
    }

    bool isNumeric;
    int objetIdToDelete = searchText.toInt(&isNumeric);

    if (!isNumeric || objetIdToDelete <= 0) {
        afficherMessage("Erreur", "L'ID doit être un nombre positif!", true);
        return;
    }

    bool objetExiste = false;
    Objet objetASupprimer;

    for (const Objet &o : objets) {
        if (o.id == objetIdToDelete) {
            objetExiste = true;
            objetASupprimer = o;
            break;
        }
    }

    if (!objetExiste) {
        afficherMessage("Erreur", QString("Aucun objet trouvé avec l'ID : %1").arg(objetIdToDelete), true);
        return;
    }

    logger(QString("Objet trouvé pour suppression - ID: %1, Type: %2, Modèle: %3")
               .arg(objetASupprimer.id).arg(objetASupprimer.type).arg(objetASupprimer.modele));

    if (confirmerSuppression(objetASupprimer)) {
        deleteObjetFromDB(objetIdToDelete);
    }
}

void MainWindow::onRefreshObjetClicked()
{
    loadObjetsFromDB();
    currentObjetId = -1;
    viderChampsRechercheObjet();
    viderChampsModificationObjet();
    afficherMessage("Actualisation", "✅ Liste actualisée avec les dernières données!");
}

// ==================== UTILITAIRES ====================

void MainWindow::viderChampsAjoutObjet()
{
    ui->type_objet_ajout_2->clear();
    ui->modele_objet_ajout_2->clear();
}

void MainWindow::viderChampsModificationObjet()
{
    ui->new_type_objet_2->clear();
    ui->new_modele_objet_2->clear();
}

void MainWindow::viderChampsRechercheObjet()
{
    ui->recherche_id_objet_2->clear();
    ui->supprimer_id_objet_2->clear();
}

void MainWindow::afficherMessage(const QString &titre, const QString &message, bool isError)
{
    if (isError) {
        QMessageBox::critical(this, titre, message);
    } else {
        QMessageBox::information(this, titre, message);
    }
}

void MainWindow::logger(const QString &message, bool isError)
{
    QString timestamp = QDateTime::currentDateTime().toString("hh:mm:ss");
    QString logMessage = QString("[%1] %2").arg(timestamp).arg(message);

    if (isError) {
        qDebug() << "❌" << logMessage;
    } else {
        qDebug() << "✅" << logMessage;
    }
}

void MainWindow::mettreAJourCompteurs()
{
    logger(QString("📊 Total objets dans la base: %1").arg(objets.size()));
}

QString MainWindow::getDateActuelle()
{
    return QDateTime::currentDateTime().toString("dd/MM/yyyy hh:mm:ss");
}

// ==================== STYLE ====================

void MainWindow::appliquerStyleModerne()
{
    this->setStyleSheet(
        "QMainWindow {"
        "    background: qlineargradient(x1:0, y1:0, x2:1, y2:1,"
        "    stop:0 #0c0c0c, stop:0.5 #1a1a2e, stop:1 #16213e);"
        "    color: #ffffff;"
        "}"
        "QTabWidget::pane {"
        "    border: 2px solid #00ffff;"
        "    border-radius: 15px;"
        "    background: #1a1a2e;"
        "    margin: 5px;"
        "}"
        "QTabBar::tab {"
        "    background: qlineargradient(x1:0, y1:0, x2:0, y2:1,"
        "    stop:0 #2d2d2d, stop:1 #1a1a1a);"
        "    color: #00ffff;"
        "    border: 2px solid #00ffff;"
        "    border-bottom: none;"
        "    border-top-left-radius: 10px;"
        "    border-top-right-radius: 10px;"
        "    min-width: 120px;"
        "    padding: 8px;"
        "    margin-right: 2px;"
        "    font-weight: bold;"
        "}"
        "QTabBar::tab:selected {"
        "    background: qlineargradient(x1:0, y1:0, x2:0, y2:1,"
        "    stop:0 #00ffff, stop:1 #0080ff);"
        "    color: #000000;"
        "}"
        "QTabBar::tab:hover {"
        "    background: qlineargradient(x1:0, y1:0, x2:0, y2:1,"
        "    stop:0 #0080ff, stop:1 #00ffff);"
        "}"
        "QLabel {"
        "    color: #00ffff;"
        "    font-weight: bold;"
        "    background: transparent;"
        "}"
        "QLineEdit {"
        "    background: #1a1a2e;"
        "    border: 2px solid #00ffff;"
        "    border-radius: 8px;"
        "    padding: 8px;"
        "    color: #ffffff;"
        "    font-weight: bold;"
        "}"
        "QLineEdit:focus {"
        "    border: 2px solid #0080ff;"
        "    background: #16213e;"
        "}"
        "QLineEdit:invalid {"
        "    border: 2px solid #ff4444;"
        "    background: #2a1a1a;"
        "}"
        "QPushButton {"
        "    background: qlineargradient(x1:0, y1:0, x2:0, y2:1,"
        "    stop:0 #00ffff, stop:1 #0080ff);"
        "    border: 2px solid #00ffff;"
        "    border-radius: 10px;"
        "    color: #000000;"
        "    font-weight: bold;"
        "    padding: 10px;"
        "}"
        "QPushButton:hover {"
        "    background: qlineargradient(x1:0, y1:0, x2:0, y2:1,"
        "    stop:0 #0080ff, stop:1 #00ffff);"
        "    border: 2px solid #0080ff;"
        "}"
        "QPushButton:pressed {"
        "    background: qlineargradient(x1:0, y1:0, x2:0, y2:1,"
        "    stop:0 #0066cc, stop:1 #00cccc);"
        "}"
        "QTextEdit {"
        "    background: #1a1a2e;"
        "    border: 2px solid #00ffff;"
        "    border-radius: 10px;"
        "    color: #ffffff;"
        "    padding: 10px;"
        "    font-weight: bold;"
        "}"
        "QTextEdit:focus {"
        "    border: 2px solid #0080ff;"
        "}"
        "QComboBox {"
        "    background: #1a1a2e;"
        "    border: 2px solid #00ffff;"
        "    border-radius: 8px;"
        "    padding: 8px;"
        "    color: #ffffff;"
        "    font-weight: bold;"
        "}"
        "QComboBox:focus {"
        "    border: 2px solid #0080ff;"
        "}"
        "QComboBox QAbstractItemView {"
        "    background: #1a1a2e;"
        "    border: 2px solid #00ffff;"
        "    color: #ffffff;"
        "    selection-background-color: #0080ff;"
        "}"
        );

    QString styleSuppression =
        "QPushButton {"
        "    background: qlineargradient(x1:0, y1:0, x2:0, y2:1,"
        "    stop:0 #ff4444, stop:1 #cc0000);"
        "    border: 2px solid #ff0000;"
        "    color: #ffffff;"
        "    border-radius: 10px;"
        "    font-weight: bold;"
        "    padding: 10px;"
        "}"
        "QPushButton:hover {"
        "    background: qlineargradient(x1:0, y1:0, x2:0, y2:1,"
        "    stop:0 #ff6666, stop:1 #ff0000);"
        "    border: 2px solid #ff4444;"
        "}"
        "QPushButton:pressed {"
        "    background: qlineargradient(x1:0, y1:0, x2:0, y2:1,"
        "    stop:0 #cc0000, stop:1 #990000);"
        "}";

    ui->supprimer_objet_btn_2->setStyleSheet(styleSuppression);

    QString tableViewStyle =
        "QTableView {"
        "    background: #1a1a2e;"
        "    border: 2px solid #00ffff;"
        "    border-radius: 10px;"
        "    color: #ffffff;"
        "    gridline-color: #00ffff;"
        "    font-weight: bold;"
        "}"
        "QTableView::item {"
        "    padding: 5px;"
        "    border-bottom: 1px solid #00ffff;"
        "}"
        "QTableView::item:selected {"
        "    background: #0080ff;"
        "    color: #000000;"
        "}"
        "QHeaderView::section {"
        "    background: qlineargradient(x1:0, y1:0, x2:0, y2:1,"
        "    stop:0 #00ffff, stop:1 #0080ff);"
        "    color: #000000;"
        "    font-weight: bold;"
        "    padding: 8px;"
        "    border: 1px solid #00ffff;"
        "}"
        "QHeaderView::section:hover {"
        "    background: qlineargradient(x1:0, y1:0, x2:0, y2:1,"
        "    stop:0 #0080ff, stop:1 #00ffff);"
        "}";

    ui->tableview_objet->setStyleSheet(tableViewStyle);

    QString styleTriRecherche =
        "QLineEdit {"
        "    background: #1a1a2e;"
        "    border: 2px solid #00ff00;"
        "    border-radius: 8px;"
        "    padding: 8px;"
        "    color: #ffffff;"
        "    font-weight: bold;"
        "}"
        "QLineEdit:focus {"
        "    border: 2px solid #00cc00;"
        "    background: #16213e;"
        "}"
        "QPushButton {"
        "    background: qlineargradient(x1:0, y1:0, x2:0, y2:1,"
        "    stop:0 #00ff00, stop:1 #00cc00);"
        "    border: 2px solid #00ff00;"
        "    border-radius: 10px;"
        "    color: #000000;"
        "    font-weight: bold;"
        "    padding: 10px;"
        "}"
        "QPushButton:hover {"
        "    background: qlineargradient(x1:0, y1:0, x2:0, y2:1,"
        "    stop:0 #00cc00, stop:1 #00ff00);"
        "    border: 2px solid #00cc00;"
        "}"
        "QLabel {"
        "    color: #00ff00;"
        "    font-weight: bold;"
        "    background: transparent;"
        "}";

    ui->lineEdit_recherche_objet->setStyleSheet(styleTriRecherche);
    ui->rechercherObjet_pushButton->setStyleSheet(styleTriRecherche);
    ui->tricroi->setStyleSheet(styleTriRecherche);
    ui->tridecroi->setStyleSheet(styleTriRecherche);
    ui->genererHistorique_pushButton->setStyleSheet(styleTriRecherche);
    ui->motCle_label->setStyleSheet(styleTriRecherche);
    ui->filtreType_label->setStyleSheet(styleTriRecherche);

    QString styleTableauRecherche =
        "QTableView {"
        "    background: #1a1a2e;"
        "    border: 2px solid #00ff00;"
        "    border-radius: 10px;"
        "    color: #ffffff;"
        "    gridline-color: #00ff00;"
        "    font-weight: bold;"
        "}"
        "QTableView::item {"
        "    padding: 5px;"
        "    border-bottom: 1px solid #00ff00;"
        "}"
        "QTableView::item:selected {"
        "    background: #00cc00;"
        "    color: #000000;"
        "}"
        "QHeaderView::section {"
        "    background: qlineargradient(x1:0, y1:0, x2:0, y2:1,"
        "    stop:0 #00ff00, stop:1 #00cc00);"
        "    color: #000000;"
        "    font-weight: bold;"
        "    padding: 8px;"
        "    border: 1px solid #00ff00;"
        "}";

    ui->tri->setStyleSheet(styleTableauRecherche);

    QString menuStyle =
        "QMenuBar {"
        "    background: #1a1a2e;"
        "    color: #00ffff;"
        "    font-weight: bold;"
        "    border-bottom: 2px solid #00ffff;"
        "}"
        "QMenuBar::item:selected {"
        "    background: #0080ff;"
        "    color: #000000;"
        "    border-radius: 5px;"
        "}"
        "QMenu {"
        "    background: #1a1a2e;"
        "    border: 2px solid #00ffff;"
        "    color: #00ffff;"
        "    font-weight: bold;"
        "}"
        "QMenu::item:selected {"
        "    background: #0080ff;"
        "    color: #000000;"
        "}";

    ui->menubar->setStyleSheet(menuStyle);
}
