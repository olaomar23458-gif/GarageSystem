#include "dashboard.h"
#include "ui_dashboard.h"
#include <QtSql/QSqlQuery>
#include <QtSql/QSqlError>
#include <QMessageBox>
#include <QPushButton>
#include <QFile>
#include <QTextStream>
#include <QFileDialog>
#include <QStringConverter>

Dashboard::Dashboard(QWidget *parent)
    : QWidget(parent)
    , ui(new Ui::Dashboard)
{
    ui->setupUi(this);

    // ربط جميع الأزرار بالكود
    connect(ui->pushButton_6, &QPushButton::clicked, this, &Dashboard::onEntryClicked);
    connect(ui->pushButton_7, &QPushButton::clicked, this, &Dashboard::onExitClicked);
    connect(ui->pushButton_8, &QPushButton::clicked, this, &Dashboard::onSearchClicked);
    connect(ui->pushButton_9, &QPushButton::clicked, this, &Dashboard::onExportClicked);

    updateMap();
}

Dashboard::~Dashboard()
{
    delete ui;
}

// 1. تحديث الخريطة بالألوان
void Dashboard::updateMap()
{
    QPushButton* slotsBtns[5] = {
        ui->pushButton, ui->pushButton_2, ui->pushButton_3, ui->pushButton_4, ui->pushButton_5
    };

    QSqlQuery query("SELECT slot_id, is_occupied FROM parking_slots ORDER BY slot_id ASC");
    int i = 0;
    while (query.next() && i < 5) {
        int occupied = query.value(1).toInt();
        if (occupied == 0) {
            slotsBtns[i]->setStyleSheet("background-color: #2ecc71; color: white; font-weight: bold;");
        } else {
            slotsBtns[i]->setStyleSheet("background-color: #e74c3c; color: white; font-weight: bold;");
        }
        i++;
    }
}

// 2. تسجيل دخول عربية جديدة
void Dashboard::onEntryClicked()
{
    QString plate = ui->lineEdit->text().trimmed();
    QString type  = ui->lineEdit_2->text().trimmed();
    QString owner = ui->lineEdit_3->text().trimmed();
    QString phone = ui->lineEdit_4->text().trimmed();

    if (plate.isEmpty()) {
        QMessageBox::warning(this, "تنبيه", "من فضلك أدخل رقم اللوحة!");
        return;
    }

    QSqlQuery checkDup;
    checkDup.prepare("SELECT COUNT(*) FROM parking_records WHERE plate_number = :plate AND status = 'active'");
    checkDup.bindValue(":plate", plate);
    checkDup.exec();
    if (checkDup.next() && checkDup.value(0).toInt() > 0) {
        QMessageBox::critical(this, "خطأ", "هذه السيارة موجودة بالفعل داخل الجراج!");
        return;
    }

    QSqlQuery findSlot("SELECT slot_id, slot_number FROM parking_slots WHERE is_occupied = 0 LIMIT 1");
    if (!findSlot.next()) {
        QMessageBox::critical(this, "الجراج ممتلئ", "عذراً، لا توجد أماكن فارغة في الجراج حالياً!");
        return;
    }

    int slotId = findSlot.value(0).toInt();
    QString slotNum = findSlot.value(1).toString();

    QSqlQuery insertCar;
    insertCar.prepare("INSERT INTO parking_records (plate_number, car_type, owner_name, phone_number, slot_id) "
                      "VALUES (:plate, :type, :owner, :phone, :slot)");
    insertCar.bindValue(":plate", plate);
    insertCar.bindValue(":type", type);
    insertCar.bindValue(":owner", owner);
    insertCar.bindValue(":phone", phone);
    insertCar.bindValue(":slot", slotId);

    if (insertCar.exec()) {
        QSqlQuery occupySlot;
        occupySlot.prepare("UPDATE parking_slots SET is_occupied = 1 WHERE slot_id = :slot");
        occupySlot.bindValue(":slot", slotId);
        occupySlot.exec();

        QMessageBox::information(this, "تم الدخول", "تم تسجيل دخول السيارة بنجاح في مكان: " + slotNum);

        ui->lineEdit->clear();
        ui->lineEdit_2->clear();
        ui->lineEdit_3->clear();
        ui->lineEdit_4->clear();
        updateMap();
    }
}

// 3. تسجيل خروج عربية وحساب التكلفة
void Dashboard::onExitClicked()
{
    QString plate = ui->lineEdit_5->text().trimmed();
    if (plate.isEmpty()) {
        QMessageBox::warning(this, "تنبيه", "أدخل رقم اللوحة المراد خروجها!");
        return;
    }

    QSqlQuery findCar;
    findCar.prepare("SELECT record_id, slot_id, GREATEST(1, TIMESTAMPDIFF(HOUR, entry_time, NOW())) * 10 "
                    "FROM parking_records WHERE plate_number = :plate AND status = 'active'");
    findCar.bindValue(":plate", plate);

    if (findCar.exec() && findCar.next()) {
        int recordId = findCar.value(0).toInt();
        int slotId   = findCar.value(1).toInt();
        double cost  = findCar.value(2).toDouble();

        QSqlQuery updateRecord;
        updateRecord.prepare("UPDATE parking_records SET exit_time = NOW(), total_cost = :cost, status = 'completed' WHERE record_id = :id");
        updateRecord.bindValue(":cost", cost);
        updateRecord.bindValue(":id", recordId);
        updateRecord.exec();

        QSqlQuery freeSlot;
        freeSlot.prepare("UPDATE parking_slots SET is_occupied = 0 WHERE slot_id = :slot");
        freeSlot.bindValue(":slot", slotId);
        freeSlot.exec();

        QMessageBox::information(this, "تم الخروج", "تم تسجيل خروج السيارة.\nالتكلفة الإجمالية: " + QString::number(cost) + " جنيه");
        ui->lineEdit_5->clear();
        updateMap();
    } else {
        QMessageBox::warning(this, "غير موجودة", "لا توجد سيارة نشطة بهذا الرقم داخل الجراج!");
    }
}

// 4. ميزة البحث السريع
void Dashboard::onSearchClicked()
{
    QString keyword = ui->lineEdit_6->text().trimmed();
    if (keyword.isEmpty()) {
        QMessageBox::warning(this, "تنبيه", "اكتب رقم اللوحة أو اسم المالك للبحث!");
        return;
    }

    QSqlQuery searchQuery;
    searchQuery.prepare("SELECT plate_number, car_type, owner_name, phone_number, entry_time, status "
                        "FROM parking_records WHERE plate_number LIKE :kw OR owner_name LIKE :kw ORDER BY record_id DESC LIMIT 1");
    searchQuery.bindValue(":kw", "%" + keyword + "%");

    if (searchQuery.exec() && searchQuery.next()) {
        QString info = "رقم اللوحة: " + searchQuery.value(0).toString() + "\n"
                       + "نوع العربية: " + searchQuery.value(1).toString() + "\n"
                       + "اسم المالك: " + searchQuery.value(2).toString() + "\n"
                       + "التليفون: " + searchQuery.value(3).toString() + "\n"
                       + "وقت الدخول: " + searchQuery.value(4).toString() + "\n"
                       + "الحالة: " + (searchQuery.value(5).toString() == "active" ? "داخل الجراج حالياً" : "غادرت الجراج");
        QMessageBox::information(this, "نتيجة البحث", info);
    } else {
        QMessageBox::information(this, "نتيجة البحث", "لا توجد بيانات مطابقة لعملية البحث.");
    }
}

// 5. ميزة تصدير تقرير Excel اليومي
void Dashboard::onExportClicked()
{
    QString fileName = QFileDialog::getSaveFileName(this, "حفظ تقرير Excel", "Garage_Report.csv", "Excel CSV (*.csv)");
    if (fileName.isEmpty()) return;

    QFile file(fileName);
    if (!file.open(QIODevice::WriteOnly | QIODevice::Text)) {
        QMessageBox::critical(this, "خطأ", "تعذر إنشاء الملف!");
        return;
    }

    QTextStream out(&file);
    out.setEncoding(QStringConverter::Utf8);
    out << "\xEF\xBB\xBF";
    out << "رقم اللوحة,نوع العربية,اسم المالك,التليفون,وقت الدخول,وقت الخروج,التكلفة (جنيه),الحالة\n";

    QSqlQuery query("SELECT plate_number, car_type, owner_name, phone_number, entry_time, exit_time, total_cost, status "
                    "FROM parking_records WHERE DATE(entry_time) = CURDATE()");

    double totalRevenue = 0;
    while (query.next()) {
        out << query.value(0).toString() << ","
            << query.value(1).toString() << ","
            << query.value(2).toString() << ","
            << query.value(3).toString() << ","
            << query.value(4).toString() << ","
            << query.value(5).toString() << ","
            << query.value(6).toString() << ","
            << query.value(7).toString() << "\n";
        totalRevenue += query.value(6).toDouble();
    }

    out << ",,,,,,إجمالي الإيرادات اليومية:," << totalRevenue << "\n";
    file.close();

    QMessageBox::information(this, "تم التصدير", "تم حفظ تقرير الإيرادات بنجاح ويمكنك فتحه ببرنامج Excel!");
}
