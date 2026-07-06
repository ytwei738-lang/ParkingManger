<?php
/**
 * 提交预约：车牌号 → 插入 reservations 表
 * MySQL 触发器自动处理 P_reserve_count + 1
 */
header('Content-type: application/json; charset=utf-8');
header('Access-Control-Allow-Origin: *');

// ========== 数据库配置 ==========
$servername = "localhost:3306";
$username   = "root";
$password   = "root";
$database   = "car";

$licence_plate = isset($_GET['licence_plate']) ? trim($_GET['licence_plate']) : '';
$licence_name  = isset($_GET['licence_name'])  ? trim($_GET['licence_name'])  : '';

if(empty($licence_plate) || empty($licence_name)) {
    echo json_encode(["error" => "车牌号和停车场名不能为空"]);
    exit;
}

try {
    $conn = new PDO("mysql:host=$servername;dbname=$database;charset=utf8",
                     $username, $password);
    $conn->setAttribute(PDO::ATTR_ERRMODE, PDO::ERRMODE_EXCEPTION);

    // 检查是否已有该车牌的未过期预约
    $check = $conn->prepare("SELECT id FROM reservations WHERE license_plate = :plate");
    $check->execute([':plate' => $licence_plate]);
    if($check->fetch()) {
        echo json_encode(["error" => "该车牌已有预约，请勿重复"]);
        exit;
    }

    // 插入 reservations 表（触发器自动 P_reserve_count + 1）
    $stmt = $conn->prepare(
        "INSERT INTO reservations (license_plate, P_name) VALUES (:plate, :park)"
    );
    $stmt->execute([':plate' => $licence_plate, ':park' => $licence_name]);

    // ★ TCP 实时通知 Qt 客户端（无需轮询）
    $tcp = @fsockopen('127.0.0.1', 9527, $errno, $errstr, 2);
    if($tcp) {
        fwrite($tcp, "reservation_updated");
        fclose($tcp);
    }

    echo json_encode(["success" => true, "message" => "预约成功！30分钟内到达有效"]);
} catch(PDOException $e) {
    echo json_encode(["error" => "预约失败: " . $e->getMessage()]);
}
?>