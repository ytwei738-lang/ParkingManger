<?php
/**
 * 获取停车场列表及剩余车位
 * 查询订阅小程序 → PHP → MySQL
 */
header('Content-type: application/json; charset=utf-8');
header('Access-Control-Allow-Origin: *');

// ========== 数据库配置（从 parkinginit.json 读取同款） ==========
$servername = "localhost:3306";
$username   = "root";           // 改成你的MySQL账号
$password   = "root";  // 改成你的MySQL密码
$database   = "car";       // 改成你的数据库名

try {
    $conn = new PDO("mysql:host=$servername;dbname=$database;charset=utf8",
                     $username, $password);
    $conn->setAttribute(PDO::ATTR_ERRMODE, PDO::ERRMODE_EXCEPTION);

    // 查询停车场名称和剩余车位
    $sql = "SELECT P_name, P_all_count - P_reserve_count - P_now_count AS surplus FROM parking;";
    $result = $conn->query($sql);

    $parking_lots = [];
    while ($row = $result->fetch(PDO::FETCH_ASSOC)) {
        $parking_lots[] = [
            "place_names"  => $row["P_name"],
            "place_number" => $row["surplus"]
        ];
    }

    echo json_encode($parking_lots, JSON_UNESCAPED_UNICODE);
} catch(PDOException $e) {
    echo json_encode(["error" => "数据库连接失败: " . $e->getMessage()]);
}
?>