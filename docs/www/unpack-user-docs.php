<?php
$token = '9f3a7c2e1b5d4806';

if (!isset($_GET['token']) || $_GET['token'] !== $token) {
    http_response_code(403);
    echo 'Forbidden';
    exit;
}

if ($_SERVER['REQUEST_METHOD'] !== 'POST' || !isset($_FILES['file'])) {
    http_response_code(400);
    echo 'POST a file field named "file"';
    exit;
}

$upload = $_FILES['file'];

if ($upload['error'] !== UPLOAD_ERR_OK) {
    http_response_code(500);
    echo 'Upload error: ' . $upload['error'];
    exit;
}

$zip = new ZipArchive;
if ($zip->open($upload['tmp_name']) !== true) {
    http_response_code(500);
    echo 'Failed to open archive';
    exit;
}

$zip->extractTo(__DIR__);
$zip->close();

echo 'OK: ' . $upload['size'] . ' bytes extracted';
