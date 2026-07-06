/**
 * 停车场管理系统 — 单元测试
 * 使用 QTest 框架验证核心逻辑
 */
#include <QtTest/QtTest>
#include <QString>
#include <QDateTime>
#include <QCryptographicHash>

// ========== 被测函数 ==========

// 从 login.cpp 复制的加密函数（生产代码在 login.cpp）
QString encryptPassword(QString password) {
    QByteArray passwordBytes = password.toUtf8();
    QByteArray hashBytes = QCryptographicHash::hash(
        passwordBytes, QCryptographicHash::Sha256);
    return QString::fromLatin1(hashBytes.toHex());
}

// 从 car.cpp 提取的车牌校验逻辑
bool validatePlateNumber(const QString &license_plate) {
    if(license_plate.length() != 7 && license_plate.length() != 8)
        return false;
    QString province = QStringLiteral(
        "京津沪渝冀豫云辽黑湘皖鲁新苏浙赣鄂桂甘晋蒙陕吉闽贵粤青藏川宁琼");
    if(!province.contains(license_plate.left(1)))
        return false;
    QString letter = "ABCDEFGHJKLMNPQRSTUVWXYZ";
    if(!letter.contains(license_plate.mid(1, 1)))
        return false;
    return true;
}

// 费用计算逻辑（纯计算部分，不含数据库查询）
int calculateFee(int hours, int p_fee) {
    if(hours < 0.5) return 0;
    return hours * p_fee;
}

// 从秒数计算停车时长（小时）
int calculateHours(qint64 seconds) {
    return static_cast<int>(std::abs(seconds) / 3600);
}

// ========== 测试类 ==========
class TestParking : public QObject
{
    Q_OBJECT

private slots:
    // --- 密码加密测试 ---
    void testEncryptPassword()
    {
        // 相同密码应产生相同哈希
        QString hash1 = encryptPassword("admin123");
        QString hash2 = encryptPassword("admin123");
        QCOMPARE(hash1, hash2);

        // 不同密码应产生不同哈希
        QString hash3 = encryptPassword("admin456");
        QVERIFY(hash1 != hash3);

        // 哈希长度应为64（SHA256）
        QCOMPARE(hash1.length(), 64);

        // 空密码处理
        QString emptyHash = encryptPassword("");
        QCOMPARE(emptyHash.length(), 64);
        QVERIFY(!emptyHash.isEmpty());
    }

    // --- 车牌格式校验 ---
    void testValidatePlate_data()
    {
        QTest::addColumn<QString>("plate");
        QTest::addColumn<bool>("expected");

        // 正确车牌
        QTest::newRow("京A12345")   << "京A12345" << true;
        QTest::newRow("沪B56789")   << "沪B56789" << true;
        QTest::newRow("苏A77778")   << "苏A77778" << true;
        QTest::newRow("粤C88888")   << "粤C88888" << true;
        QTest::newRow("川A00000")   << "川A00000" << true;

        // 新能源8位车牌
        QTest::newRow("新能源")     << "京AD12345" << true;

        // 错误：首字不是省份
        QTest::newRow("仅字母")     << "XA12345" << false;
        QTest::newRow("数字开头")   << "0A12345" << false;

        // 错误：第二位不是大写字母
        QTest::newRow("第二位数")   << "京112345" << false;
        QTest::newRow("第二位小写") << "京a12345" << false;
        QTest::newRow("第二位O")    << "京O12345" << false;  // O不在合法字母集

        // 错误：长度不对
        QTest::newRow("空串")       << "" << false;
        QTest::newRow("6位")        << "京A1234" << false;
        QTest::newRow("9位")        << "京A1234567" << false;
        QTest::newRow("4位")        << "京A12" << false;
    }

    void testValidatePlate()
    {
        QFETCH(QString, plate);
        QFETCH(bool, expected);
        QCOMPARE(validatePlateNumber(plate), expected);
    }

    // --- 费用计算 ---
    void testCalculateFee()
    {
        // 少于半小时免费
        QCOMPARE(calculateFee(0, 5), 0);
        QCOMPARE(calculateFee(0, 5), 0);

        // 正好1小时
        QCOMPARE(calculateFee(1, 10), 10);

        // 2小时
        QCOMPARE(calculateFee(2, 8), 16);

        // 3小时
        QCOMPARE(calculateFee(3, 5), 15);

        // 零费用
        QCOMPARE(calculateFee(5, 0), 0);
    }

    // --- 时长计算 ---
    void testCalculateHours()
    {
        // 3600秒 = 1小时
        QCOMPARE(calculateHours(3600), 1);

        // 1800秒 = 0小时（不足半小时时 fee_charge 里有 <0.5 判断）
        QCOMPARE(calculateHours(1800), 0);

        // 7200秒 = 2小时
        QCOMPARE(calculateHours(7200), 2);

        // 5400秒 = 1小时
        QCOMPARE(calculateHours(5400), 1);

        // 负值（出库时间早于入库，异常情况）
        QCOMPARE(calculateHours(-3600), 1);
    }

    // --- 边界测试 ---
    void testEdgeCases()
    {
        // 特殊字符
        QVERIFY(!validatePlateNumber("京A1234;DROP TABLE"));

        // 空格
        QVERIFY(!validatePlateNumber(" 京A12345"));

        // 尾部空格
        QVERIFY(!validatePlateNumber("京A12345 "));
    }
};

QTEST_MAIN(TestParking)
#include "test_parking.moc"

