#include "connection.h"

Connection::Connection()
{
}

bool Connection::createconnect()
{
    if (QSqlDatabase::contains("oracle_connection")) {
        QSqlDatabase::removeDatabase("oracle_connection");
    }

    QSqlDatabase db = QSqlDatabase::addDatabase("QODBC", "oracle_connection");

    // Credentials are read from environment variables so that no secret is
    // ever committed to the repository. See README.md for the setup.
    QString dsn = qEnvironmentVariable("DB_DSN", "Source_Projet2A");
    db.setDatabaseName(dsn);
    db.setUserName(qEnvironmentVariable("DB_USER"));
    db.setPassword(qEnvironmentVariable("DB_PASSWORD"));

    if (!db.open()) {
        QString error = db.lastError().text();
        qDebug() << "❌ Échec connexion ODBC:" << error;

        QMessageBox::critical(nullptr, "Erreur de connexion",
                              "Impossible de se connecter à la base de données Oracle.\n\n"
                              "Détails: " + error);
        return false;
    }

    qDebug() << "✅ Connexion à Oracle réussie via ODBC!";

    QSqlQuery testQuery(db);
    if (testQuery.exec("SELECT 1 FROM DUAL")) {
        qDebug() << "✅ Test de connexion réussi";
    } else {
        qDebug() << "❌ Test de connexion échoué:" << testQuery.lastError().text();
        db.close();
        return false;
    }

    return true;
}
