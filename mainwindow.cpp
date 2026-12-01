#include "mainwindow.h"
#include "ui_mainwindow.h"
#include <QtSql/QSqlDatabase>
#include <QtSql/QSqlQuery>
#include <QtSql/QSqlError>
#include <QMessageBox>
#include "dashboard.h"


MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent)
    , ui(new Ui::MainWindow)
{
    ui->setupUi(this);
    connect(ui->pushButton, &QPushButton::clicked, this, &MainWindow::onPushButtonClicked);

    // يخلي الباسورد يظهر على شكل نجوم
    ui->lineEdit_2->setEchoMode(QLineEdit::Password);
}

MainWindow::~MainWindow()
{
    delete ui;
}

void MainWindow::onPushButtonClicked()
{
    QSqlDatabase db = QSqlDatabase::addDatabase("QODBC");
    db.setDatabaseName("Driver={MySQL ODBC 26.10 Unicode Driver};Server=127.0.0.1;Port=3306;Database=garage_db;User=root;Password=;");


    // 2. تجربة الاتصال
    if (!db.open()) {
        QMessageBox::critical(this, "خطأ في الاتصال", "فشل الاتصال بقاعدة البيانات:\n" + db.lastError().text());
        return;
    }

    // 3. قراءة الاسم والباسورد اللي الكاشير كتبهم
    QString username = ui->lineEdit->text();
    QString password = ui->lineEdit_2->text();

    // 4. البحث في جدول users
    QSqlQuery query;
    query.prepare("SELECT full_name FROM users WHERE username = :user AND password = :pass");
    query.bindValue(":user", username);
    query.bindValue(":pass", password);


    if (query.exec() && query.next()) {
        QString adminName = query.value(0).toString();
        QMessageBox::information(this, "تم الدخول بنجاح", "أهلاً بك يا " + adminName);
        Dashboard *dash = new Dashboard();
        dash->show();
        this->close();

    } else {
        QMessageBox::warning(this, "بيانات خاطئة", "اسم المستخدم أو كلمة المرور غير صحيحة!");
    }

}


