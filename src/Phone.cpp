#include "Phone.h"
#include "Config.h"
#include "esp_http_server.h"
#include "esp_wifi.h"
#include "freertos/FreeRTOS.h"
#include "freertos/queue.h"
#include <atomic>
#include <cstdio>
#include <cstring>

namespace Phone {
namespace {
extern const char page[] asm("_binary_phone_html_start");
extern const char pageEnd[] asm("_binary_phone_html_end");
QueueHandle_t commands;
std::atomic<Color> displayed{Color::Off};
std::atomic<unsigned> nodes{1};
char ssid[32];

esp_err_t index(httpd_req_t *req) {
    httpd_resp_set_type(req, "text/html; charset=utf-8");
    httpd_resp_set_hdr(req, "X-Frame-Options", "DENY");
    return httpd_resp_send(req, page, pageEnd - page);
}

esp_err_t status(httpd_req_t *req) {
    char json[96];
    snprintf(json, sizeof(json), "{\"wifi\":\"%s\",\"color\":\"%s\",\"nodes\":%u}",
             ssid, colorName(displayed.load()), nodes.load());
    httpd_resp_set_type(req, "application/json");
    httpd_resp_set_hdr(req, "Cache-Control", "no-store");
    return httpd_resp_sendstr(req, json);
}

esp_err_t press(httpd_req_t *req) {
    char key;
    if (req->content_len != 1 || httpd_req_get_hdr_value_len(req, "X-Mesh") != 1 ||
        httpd_req_recv(req, &key, 1) != 1 || key < '1' || key > '4')
        return httpd_resp_send_err(req, HTTPD_400_BAD_REQUEST, "Invalid key");
    // Сетью управляет основная задача. HTTP только передаёт ей команду.
    const Color color = buttonColor(1u << (key - '1'));
    if (xQueueSend(commands, &color, 0) != pdTRUE)
        return httpd_resp_send_err(req, HTTPD_500_INTERNAL_SERVER_ERROR, "Busy");
    return httpd_resp_sendstr(req, "OK");
}
}

esp_err_t configureAP() {
    uint8_t mac[6];
    esp_err_t err = esp_wifi_get_mac(WIFI_IF_STA, mac);
    if (err != ESP_OK) return err;
    snprintf(ssid, sizeof(ssid), "MeshLab-%02X%02X", mac[4], mac[5]);
    wifi_config_t config{};
    static_assert(sizeof(Config::wifiPassword) >= 9 && sizeof(Config::wifiPassword) <= 64);
    memcpy(config.ap.ssid, ssid, strlen(ssid));
    memcpy(config.ap.password, Config::wifiPassword, sizeof(Config::wifiPassword));
    config.ap.channel = Config::channel;
    config.ap.authmode = WIFI_AUTH_WPA2_PSK;
    config.ap.max_connection = 4;
    return esp_wifi_set_config(WIFI_IF_AP, &config);
}

esp_err_t start() {
    commands = xQueueCreate(8, sizeof(Color));
    if (!commands) return ESP_ERR_NO_MEM;
    httpd_config_t config = HTTPD_DEFAULT_CONFIG();
    config.lru_purge_enable = true;
    httpd_handle_t server = nullptr;
    esp_err_t err = httpd_start(&server, &config);
    if (err != ESP_OK) return err;
    httpd_uri_t route{};
    route.uri = "/";
    route.method = HTTP_GET;
    route.handler = index;
    err = httpd_register_uri_handler(server, &route);
    if (err != ESP_OK) return err;
    route.uri = "/state";
    route.handler = status;
    err = httpd_register_uri_handler(server, &route);
    if (err != ESP_OK) return err;
    route.uri = "/key";
    route.method = HTTP_POST;
    route.handler = press;
    err = httpd_register_uri_handler(server, &route);
    if (err == ESP_OK) printf("[PHONE] %s http://192.168.4.1/\n", ssid);
    return err;
}

void update(Color color, unsigned count) {
    displayed.store(color);
    nodes.store(count);
}

bool takeCommand(Color &color) {
    return commands && xQueueReceive(commands, &color, 0) == pdTRUE;
}
}
