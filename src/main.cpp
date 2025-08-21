#include <Arduino.h>
#include <WiFi.h>
#include "esp_camera.h"
#include "WebServer.h"

// Configuração da câmera
#define PWDN_GPIO_NUM     32
#define RESET_GPIO_NUM    -1
#define XCLK_GPIO_NUM      0
#define SIOD_GPIO_NUM     26
#define SIOC_GPIO_NUM     27
#define Y9_GPIO_NUM       35
#define Y8_GPIO_NUM       34
#define Y7_GPIO_NUM       39
#define Y6_GPIO_NUM       36
#define Y5_GPIO_NUM       21
#define Y4_GPIO_NUM       19
#define Y3_GPIO_NUM       18
#define Y2_GPIO_NUM        5
#define VSYNC_GPIO_NUM    25
#define HREF_GPIO_NUM     23
#define PCLK_GPIO_NUM     22

// Configuração do Access Point
const char* ap_ssid = "ESP32-CAM";
const char* ap_password = "12345678";

WebServer server(80);

// Configuração dos motores
#define MOTOR1_PIN1 12
#define MOTOR1_PIN2 13
#define MOTOR2_PIN1 14
#define MOTOR2_PIN2 15

// Inicializa os motores
void setupMotors() {
    pinMode(MOTOR1_PIN1, OUTPUT);
    pinMode(MOTOR1_PIN2, OUTPUT);
    pinMode(MOTOR2_PIN1, OUTPUT);
    pinMode(MOTOR2_PIN2, OUTPUT);
    digitalWrite(MOTOR1_PIN1, LOW);
    digitalWrite(MOTOR1_PIN2, LOW);
    digitalWrite(MOTOR2_PIN1, LOW);
    digitalWrite(MOTOR2_PIN2, LOW);
}

// Funções de movimento
void moveForward() {
    Serial.println("Movimento: Frente");
    analogWrite(MOTOR1_PIN1, 110);
    analogWrite(MOTOR1_PIN2, 0);
    analogWrite(MOTOR2_PIN1, 100);
    analogWrite(MOTOR2_PIN2, 0);
}

void moveBackward() {
    Serial.println("Movimento: Trás");
    analogWrite(MOTOR1_PIN1, 0);
    analogWrite(MOTOR1_PIN2, 110);
    analogWrite(MOTOR2_PIN1, 0);
    analogWrite(MOTOR2_PIN2, 100);
}

void turnLeft() {
    Serial.println("Movimento: Esquerda");
    analogWrite(MOTOR1_PIN1, 0);
    analogWrite(MOTOR1_PIN2, 0);
    analogWrite(MOTOR2_PIN1, 100); // Ativa o motor direito
    analogWrite(MOTOR2_PIN2, 0);
}

void turnRight() {
    Serial.println("Movimento: Direita");
    analogWrite(MOTOR1_PIN1, 100); // Ativa o motor esquerdo
    analogWrite(MOTOR1_PIN2, 0);
    analogWrite(MOTOR2_PIN1, 0); // Para o motor direito
    analogWrite(MOTOR2_PIN2, 0);
}

void stopMotors() {
    Serial.println("Movimento: Parar");
    analogWrite(MOTOR1_PIN1, 0);
    analogWrite(MOTOR1_PIN2, 0);
    analogWrite(MOTOR2_PIN1, 0);
    analogWrite(MOTOR2_PIN2, 0);
}

// Inicializa a câmera
void setupCamera() {
    camera_config_t config;
    config.ledc_channel = LEDC_CHANNEL_0;
    config.ledc_timer = LEDC_TIMER_0;
    config.pin_d0 = Y2_GPIO_NUM;
    config.pin_d1 = Y3_GPIO_NUM;
    config.pin_d2 = Y4_GPIO_NUM;
    config.pin_d3 = Y5_GPIO_NUM;
    config.pin_d4 = Y6_GPIO_NUM;
    config.pin_d5 = Y7_GPIO_NUM;
    config.pin_d6 = Y8_GPIO_NUM;
    config.pin_d7 = Y9_GPIO_NUM;
    config.pin_xclk = XCLK_GPIO_NUM;
    config.pin_pclk = PCLK_GPIO_NUM;
    config.pin_vsync = VSYNC_GPIO_NUM;
    config.pin_href = HREF_GPIO_NUM;
    config.pin_sccb_sda = SIOD_GPIO_NUM;
    config.pin_sccb_scl = SIOC_GPIO_NUM;
    config.pin_pwdn = PWDN_GPIO_NUM;
    config.pin_reset = RESET_GPIO_NUM;
    config.xclk_freq_hz = 20000000;
    config.pixel_format = PIXFORMAT_JPEG;

    if (psramFound()) {
        config.frame_size = FRAMESIZE_QVGA;
        config.jpeg_quality = 12;
        config.fb_count = 1;
    } else {
        config.frame_size = FRAMESIZE_QQVGA;
        config.jpeg_quality = 12;
        config.fb_count = 1;
    }

    esp_err_t err = esp_camera_init(&config);
    if (err != ESP_OK) {
        Serial.printf("Erro ao inicializar a câmera: 0x%x\n", err);
        return;
    }
    Serial.println("Câmera inicializada com sucesso!");
}

// Captura o feed da câmera
void handleCapture() {
    camera_fb_t* fb = esp_camera_fb_get();
    if (!fb) {
        server.send(500, "text/plain", "Erro ao capturar imagem");
        return;
    }

    server.setContentLength(fb->len);
    server.send(200, "image/jpeg", "");
    WiFiClient client = server.client();
    if (client.connected()) {
        client.write(fb->buf, fb->len);
    }
    esp_camera_fb_return(fb);
}

// Página HTML com joystick e feed da câmera
void handleRoot() {
    String html = R"rawliteral(
        <!DOCTYPE html>
        <html lang="en">
        <head>
            <meta charset="UTF-8">
            <meta name="viewport" content="width=device-width, initial-scale=1.0">
            <title>ESP32-CAM</title>
            <style>
                body { font-family: Arial, sans-serif; text-align: center; }
                img { width: 100%; max-width: 640px; height: auto; }
                #joystick { margin: 20px auto; width: 200px; height: 200px; background: #ddd; border-radius: 50%; position: relative; }
                #knob { width: 60px; height: 60px; background: #333; border-radius: 50%; position: absolute; left: 50%; top: 50%; transform: translate(-50%, -50%); }
            </style>
        </head>
        <body>
            <h1>Projeto Integrador II B</h1>
            <img src="/capture" id="camera_feed">
            <div id="joystick">
                <div id="knob"></div>
            </div>
            <script>
                const feed = document.getElementById('camera_feed');
                setInterval(() => {
                    feed.src = '/capture?_=' + Date.now();
                }, 500);

                const joystick = document.getElementById('joystick');
                const knob = document.getElementById('knob');

                let centerX = joystick.offsetWidth / 2;
                let centerY = joystick.offsetHeight / 2;

                joystick.addEventListener('touchmove', (e) => {
                    const touch = e.touches[0];
                    const rect = joystick.getBoundingClientRect();
                    const x = touch.clientX - rect.left;
                    const y = touch.clientY - rect.top;

                    const dx = x - centerX;
                    const dy = y - centerY;
                    const distance = Math.sqrt(dx * dx + dy * dy);

                    if (distance < centerX) {
                        knob.style.left = `${x}px`;
                        knob.style.top = `${y}px`;

                        if (dy < -50) fetch('/forward'); // Frente
                        else if (dy > 50) fetch('/backward'); // Trás
                        else if (dx < -50) fetch('/left'); // Esquerda
                        else if (dx > 50) fetch('/right'); // Direita
                    }
                });

                joystick.addEventListener('touchend', () => {
                    knob.style.left = '50%';
                    knob.style.top = '50%';
                    fetch('/stop');
                });
            </script>
        </body>
        </html>
    )rawliteral";
    server.send(200, "text/html", html);
}

// Configuração inicial
void setup() {
    Serial.begin(115200);

    WiFi.softAP(ap_ssid, ap_password);
    Serial.println("Access Point criado:");
    Serial.print("SSID: ");
    Serial.println(ap_ssid);
    Serial.print("IP: ");
    Serial.println(WiFi.softAPIP());

    setupCamera();
    setupMotors();

    server.on("/", handleRoot);
    server.on("/capture", handleCapture);
    server.on("/forward", moveForward);
    server.on("/backward", moveBackward);
    server.on("/left", turnLeft);
    server.on("/right", turnRight);
    server.on("/stop", stopMotors);

    server.begin();
    Serial.println("Servidor iniciado!");
}

void loop() {
    server.handleClient();
}
