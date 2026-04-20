<?php
$token = '9f3a7c2e1b5d4806';

if (!isset($_GET['token']) || $_GET['token'] !== $token) {
    http_response_code(403);
    echo 'Forbidden';
    exit;
}

$zip_file = __DIR__ . '/docs-www.zip';

if (!file_exists($zip_file)) {
    http_response_code(404);
    echo 'No archive found';
    exit;
}

$zip = new ZipArchive;
if ($zip->open($zip_file) !== true) {
    http_response_code(500);
    echo 'Failed to open archive';
    exit;
}

$zip->extractTo(__DIR__);
$zip->close();
unlink($zip_file);

echo 'OK: extracted and cleaned up';
