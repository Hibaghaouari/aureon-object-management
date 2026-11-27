#ifndef OBJET_H
#define OBJET_H

#include <QMainWindow>
#include <QStandardItemModel>
#include <QSqlDatabase>
#include <QSqlQuery>
#include <QSqlError>
#include <QMessageBox>
#include <QDebug>
#include <QGraphicsView>
#include <QGraphicsScene>
#include <QGraphicsTextItem>
#include <QGraphicsEllipseItem>
#include <QGraphicsPathItem>
#include <QRegularExpression>
#include <QRegularExpressionValidator>
#include <QBrush>
#include <QColor>
#include <QPdfWriter>
#include <QPainter>
#include <QFileDialog>
#include <QPageSize>
#include <QPageLayout>
#include <QTableView>
#include <QConicalGradient>
#include <QFile>
#include <QTextStream>
#include <QDate>
#include <QRandomGenerator>
#include <QStringConverter>
#include <QDesktopServices>
#include <QPixmap>
#include <QImage>
#include <QBuffer>
#include <QRect>
#include <QPen>
#include <QFont>
#include <QFontMetrics>
#include <QRgb>

QT_BEGIN_NAMESPACE
namespace Ui { class MainWindow; }
QT_END_NAMESPACE

// Structure Objet
class Objet {
public:
    int id;
    QString type;
    QString modele;
    int id_client;
    QString statut;
    QDate date_ajout;

    // Constructeurs
    Objet() : id(0), id_client(0) {}
    Objet(int id, const QString& type, const QString& modele, int id_client = 0,
          const QString& statut = "Actif")
        : id(id), type(type), modele(modele), id_client(id_client), statut(statut)
    {
        date_ajout = QDate::currentDate();
    }
};
// Structure pour les statistiques
struct StatTypeObjet {
    QString type;
    int count;
    double percentage;

    StatTypeObjet(QString t, int c, double p = 0.0)
        : type(t), count(c), percentage(p) {}
};

// Structure pour les données QR Code
struct QRCodeData {
    int objetId;
    QString type;
    QString modele;
    int idClient;
    QString dateAjout;
    QPixmap qrCodePixmap;
    QString qrText;

    QRCodeData(int id = 0, QString t = "", QString m = "", int idC = 0, QString date = "")
        : objetId(id), type(t), modele(m), idClient(idC), dateAjout(date) {}
};

class MainWindow : public QMainWindow
{
    Q_OBJECT

public:
    MainWindow(QWidget *parent = nullptr);
    ~MainWindow();

private slots:
    // Slots existants
    void onObjetClicked();
    void onAjouterObjetClicked();
    void onSearchObjetClicked();
    void onModifierObjetClicked();
    void onSupprimerObjetClicked();
    void onRefreshObjetClicked();
    void onTableObjetClicked(const QModelIndex &index);
    void onRechercherObjetClicked();
    void onTrierTypeCroissantClicked();
    void onTrierTypeDecroissantClicked();
    void onReinitialiserRechercheClicked();
    void onActualiserStatsClicked();
    void onGenererPDFObjetClicked();
    void onGenererHistoriqueClicked();

    // Nouveaux slots pour QR Code
    void onAnalyserModeleClicked();
    void onGenererQRCodeClicked();
    void onTableQRCodeClicked(const QModelIndex &index);

private:
    Ui::MainWindow *ui;
    QList<Objet> objets;
    QList<Objet> objetsFiltres;
    QList<QRCodeData> qrCodesGeneres;
    int currentObjetId;
    QList<StatTypeObjet> statsTypes;
    bool triCroissant;

    // Méthodes existantes
    void initDatabase();
    bool testConnection();
    bool reconnectDatabase();
    QSqlDatabase getDatabase();
    QString getErrorMessage(const QSqlError &error);

    void loadObjetsFromDB();
    bool saveObjetToDB(const Objet &objet);
    bool updateObjetInDB(int objetId, const Objet &objet);
    bool deleteObjetFromDB(int objetId);
    bool objetExistsInDB(const QString &type, const QString &modele);
    bool objetExistsInDB(int id, const QString &type, const QString &modele);
    bool objetIdExists(int objetId);

    void initialiserControlesSaisieObjet();
    bool validerType(const QString &type, QStringList &erreurs);
    bool validerModele(const QString &modele, QStringList &erreurs);
    bool validerObjet(const Objet &objet, QStringList &erreurs);
    bool validerFormulaireAjoutObjet(QStringList &erreurs);
    bool validerFormulaireModificationObjet(QStringList &erreurs);

    void appliquerStyleModerne();
    QString getDateActuelle();
    void actualiserAffichageObjet();
    void actualiserAffichageFiltre(const QList<Objet> &objetsAAfficher);
    void selectionnerObjetDansTableau(int objetId);
    void afficherDetailsObjet(const Objet &objet);

    void viderChampsAjoutObjet();
    void viderChampsModificationObjet();
    void viderChampsRechercheObjet();
    void viderChampsTriRecherche();

    void afficherMessage(const QString &titre, const QString &message, bool isError = false);
    void logger(const QString &message, bool isError = false);
    void mettreAJourCompteurs();
    bool confirmerSuppression(const Objet &objet);

    void rechercherObjets(const QString &critere);
    void trierObjetsParPremiereLettre(bool croissant = true);
    void reinitialiserRecherche();
    void afficherStatistiquesRecherche(int total, int filtres);
    void afficherStatistiquesTriParLettre(const QList<Objet> &objetsTries, bool croissant);

    void calculerStatistiquesTypes();
    void afficherStatistiquesTableau();
    void afficherResumeStatistiques();
    void afficherStatistiquesDansTextEdit();
    void afficherStatistiquesAnalogiquesCirculaire();

    void genererPDFObjets(const QString &titre, const QString &fileName);
    QMap<QString, int> calculerStatsParType();

    QString getPremiereLettre(const QString &texte);

    void dessinerDiagrammeCirculaire(QGraphicsScene *scene, const QList<StatTypeObjet> &stats, const QRectF &zone);

    // Méthodes pour l'historique simplifié
    void genererHistoriqueObjet(int objetId);

    // NOUVELLES MÉTHODES POUR QR CODE SCANNABLE
    void initialiserQRCodeSystem();
    bool validerIDPourQRCode();
    QString genererTexteQRCode(int objetId);
    QPixmap genererQRCodeScannable(const QString &text, int size = 300);
    void dessinerPatternQRStandard(QPainter *painter, int size, int moduleSize);
    QVector<bool> encoderQRStandard(const QString &text);
    bool estModuleModifiable(int x, int y);
    void dessinerModuleQR(QPainter *painter, int x, int y, int moduleSize, bool isBlack);
    void afficherQRCodeDansTableau(const QRCodeData &qrData);
    void actualiserTableauQRCode();
    void exporterQRCode(const QRCodeData &qrData);
    void afficherDetailsQRCode(const QRCodeData &qrData);
    Objet trouverObjetParID(int objetId);
};

#endif // OBJET_H
