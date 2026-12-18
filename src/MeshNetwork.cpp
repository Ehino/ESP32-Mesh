#include "Phone.h"
#include "MeshNetwork.h"
#include "Clock.h"
#include "Hardware.h"
#include "Sound.h"
#include "State.h"
#include "cJSON.h"
#include "esp_check.h"
#include "esp_event.h"
#include "esp_netif.h"
#include "esp_now.h"
#include "esp_wifi.h"
#include "freertos/FreeRTOS.h"
#include "freertos/queue.h"
#include "nvs.h"
#include "nvs_flash.h"
#include <cstdio>
#include <cstring>
#include <map>

namespace MeshNetwork {
namespace {
constexpr size_t maxPacket = 225;
constexpr uint8_t broadcast[] = {255, 255, 255, 255, 255, 255};

struct Rx {
    char data[maxPacket + 1];
    uint32_t receivedUs;
};

struct Packet {
    uint32_t origin, boot, seq, light, hops, waitUs;
    LedState state;
};

QueueHandle_t inbox;
std::map<uint32_t, Reading> peers;
LedState led{};
PendingStart pending{};
Color displayed = Color::Off;
uint32_t selfId, boot, seq, lastSample;
uint16_t light;
bool radioReady;

esp_err_t startRadio() {
    auto err = nvs_flash_init();
    if (err != ESP_OK) return err;
    nvs_handle_t nvs;
    err = nvs_open("mesh-idf", NVS_READWRITE, &nvs);
    if (err != ESP_OK) return err;
    err = nvs_get_u32(nvs, "boot", &boot);
    if (err == ESP_ERR_NVS_NOT_FOUND) err = ESP_OK;
    if (err == ESP_OK) err = nvs_set_u32(nvs, "boot", ++boot);
    if (err == ESP_OK) err = nvs_commit(nvs);
    nvs_close(nvs);
    if (err != ESP_OK) return err;

    ESP_RETURN_ON_ERROR(esp_netif_init(), "mesh", "netif");
    ESP_RETURN_ON_ERROR(esp_event_loop_create_default(), "mesh", "events");
    if (!esp_netif_create_default_wifi_ap()) return ESP_ERR_NO_MEM;
    wifi_init_config_t config = WIFI_INIT_CONFIG_DEFAULT();
    ESP_RETURN_ON_ERROR(esp_wifi_init(&config), "mesh", "Wi-Fi init");
    ESP_RETURN_ON_ERROR(esp_wifi_set_storage(WIFI_STORAGE_RAM), "mesh", "storage");
    ESP_RETURN_ON_ERROR(esp_wifi_set_mode(WIFI_MODE_APSTA), "mesh", "mode");
    ESP_RETURN_ON_ERROR(Phone::configureAP(), "mesh", "access point");
    ESP_RETURN_ON_ERROR(esp_wifi_start(), "mesh", "Wi-Fi start");
    ESP_RETURN_ON_ERROR(esp_wifi_set_ps(WIFI_PS_NONE), "mesh", "power save");
    ESP_RETURN_ON_ERROR(esp_wifi_set_channel(Config::channel, WIFI_SECOND_CHAN_NONE), "mesh", "channel");
    uint8_t mac[6];
    ESP_RETURN_ON_ERROR(esp_wifi_get_mac(WIFI_IF_STA, mac), "mesh", "MAC");
    for (unsigned i = 2; i < 6; ++i) selfId = (selfId << 8) | mac[i];
    ESP_RETURN_ON_ERROR(esp_now_init(), "mesh", "ESP-NOW init");

    esp_now_peer_info_t peer{};
    memcpy(peer.peer_addr, broadcast, sizeof(broadcast));
    peer.channel = Config::channel;
    peer.ifidx = WIFI_IF_STA;
    return esp_now_add_peer(&peer);
}

// Wi-Fi вызывает этот обработчик из своей задачи. Разбор JSON идёт в app_main.
void enqueue(const esp_now_recv_info_t *, const uint8_t *data, int len) {
    if (len <= 0 || len > static_cast<int>(maxPacket) || memchr(data, 0, len)) return;
    Rx rx{};
    rx.receivedUs = micros();
    memcpy(rx.data, data, len);
    xQueueSend(inbox, &rx, 0);
}

void applyLed(const char *source) {
    Hardware::setColor(led.color);
    pending.active = false;
    if (led.color != displayed) {
        Sound::play(led.color == Color::Off ? Sound::Clip::Da : Sound::Clip::DoubleU);
        displayed = led.color;
    }
    printf("[LED] %s %s v=%lu author=%lu epoch=%lu localUs=%lu\n", source,
           colorName(led.color), (unsigned long)led.version, (unsigned long)led.author,
           (unsigned long)led.authorBoot, (unsigned long)micros());
}

void send(const Packet &p) {
    char json[maxPacket + 1];
    int len = snprintf(json, sizeof(json),
        "{\"p\":3,\"net\":%lu,\"id\":%lu,\"boot\":%lu,\"seq\":%lu,\"light\":%lu,"
        "\"hops\":%lu,\"wait\":%lu,\"v\":%lu,\"author\":%lu,\"epoch\":%lu,\"color\":%u}",
        (unsigned long)Config::networkTag, (unsigned long)p.origin, (unsigned long)p.boot,
        (unsigned long)p.seq, (unsigned long)p.light, (unsigned long)p.hops,
        (unsigned long)p.waitUs, (unsigned long)p.state.version, (unsigned long)p.state.author,
        (unsigned long)p.state.authorBoot, static_cast<unsigned>(p.state.color));
    if (len > 0 && len <= static_cast<int>(maxPacket))
        esp_now_send(broadcast, reinterpret_cast<const uint8_t *>(json), len);
}

void publish() {
    send({selfId, boot, ++seq, light, Config::relayHops,
          pending.active ? PendingStart::remaining(pending.at, micros()) : 0, led});
}

bool decode(const char *data, Packet &p) {
    cJSON *doc = cJSON_ParseWithOpts(data, nullptr, true);
    if (!doc) return false;
    auto field = [doc](const char *name, uint32_t &out) {
        const cJSON *item = cJSON_GetObjectItemCaseSensitive(doc, name);
        if (!cJSON_IsNumber(item) || item->valuedouble < 0 || item->valuedouble > UINT32_MAX)
            return false;
        out = static_cast<uint32_t>(item->valuedouble);
        return item->valuedouble == out;
    };
    uint32_t protocol, net, color;
    bool valid = field("p", protocol) && protocol == 3 &&
        field("net", net) && net == Config::networkTag &&
        field("id", p.origin) && p.origin && p.origin != selfId &&
        field("boot", p.boot) && p.boot && field("seq", p.seq) && p.seq &&
        field("light", p.light) && p.light <= 4095 &&
        field("hops", p.hops) && p.hops <= Config::relayHops &&
        field("wait", p.waitUs) && p.waitUs <= Config::startLeadUs &&
        field("v", p.state.version) && p.state.version < UINT32_MAX &&
        field("author", p.state.author) && field("epoch", p.state.authorBoot) &&
        field("color", color) && color <= 3;
    cJSON_Delete(doc);
    if (!valid) return false;
    p.state.color = static_cast<Color>(color);
    return p.state.version ? p.state.author && p.state.authorBoot
                           : !p.state.author && !p.state.authorBoot && color == 0;
}

void receive(const Rx &rx) {
    Packet p{};
    if (!decode(rx.data, p)) return;
    // Предел памяти для учебной сети. Отправитель определяется по исходному ID.
    auto it = peers.find(p.origin);
    if (it == peers.end()) {
        if (peers.size() >= 32) return;
        it = peers.emplace(p.origin, Reading{}).first;
    }
    const bool newSession = it->second.boot != p.boot;
    if (!it->second.update(p.boot, p.seq, millis(), p.light)) return;
    if (newSession) printf("[LIVE] id=%lu boot=%lu\n", (unsigned long)p.origin, (unsigned long)p.boot);

    const uint32_t target = rx.receivedUs + p.waitUs;
    if (led.merge(p.state)) {
        const uint32_t now = micros();
        if (PendingStart::remaining(target, now)) pending = {true, target};
        else applyLed("remote");
    }
    // Одна пересылка каждого нового пакета и максимум три промежуточных узла.
    if (p.hops) {
        --p.hops;
        p.waitUs = PendingStart::remaining(target, micros());
        send(p);
    }
}

void report(uint32_t now) {
    bool lost = false;
    for (auto it = peers.begin(); it != peers.end();) {
        if (!it->second.expired(now)) {
            ++it;
            continue;
        }
        printf("[STALE] id=%lu\n", (unsigned long)it->first);
        it = peers.erase(it);
        lost = true;
    }
    if (lost) Sound::play(Sound::Clip::Da);
    printf("[NET] self=%lu LED=%s light=%u live=%u volume=%u%%\n", (unsigned long)selfId,
           colorName(displayed), light, unsigned(peers.size()), Sound::volumePercent());
    for (const auto &peer : peers)
        printf("  id=%lu light=%u age=%lu ms\n", (unsigned long)peer.first, peer.second.light,
               (unsigned long)(now - peer.second.received));
}
}

void begin() {
    inbox = xQueueCreate(20, sizeof(Rx));
    esp_err_t err = inbox ? startRadio() : ESP_ERR_NO_MEM;
    if (err == ESP_OK) err = esp_now_register_recv_cb(enqueue);
    radioReady = err == ESP_OK;
    if (!radioReady) printf("[ERROR] radio unavailable: %s\n", esp_err_to_name(err));
    else printf("[START] id=%lu boot=%lu ESP-NOW channel=%u\n", (unsigned long)selfId,
                (unsigned long)boot, Config::channel);
    if (radioReady) ESP_ERROR_CHECK_WITHOUT_ABORT(Phone::start());
    lastSample = millis() - Config::intervalMs + selfId % 400;
}

void update() {
    if (radioReady) {
        Color requested;
        if (Phone::takeCommand(requested)) {
            printf("[PHONE] key %s\n", colorName(requested));
            command(requested);
        }
        Rx rx;
        for (unsigned i = 0; i < 8 && xQueueReceive(inbox, &rx, 0); ++i) receive(rx);
    }
    const uint32_t us = micros();
    if (pending.ready(us))
        applyLed(led.author == selfId && led.authorBoot == boot ? "local" : "remote");
    const uint32_t now = millis();
    if (now - lastSample >= Config::intervalMs) {
        lastSample = now;
        light = Hardware::readLight();
        if (radioReady) publish();
        report(now);
    }
    Phone::update(displayed, 1 + peers.size());
}

void command(Color color) {
    led = {led.version + 1, selfId, boot, color};
    if (radioReady && !peers.empty()) {
        const uint32_t now = micros();
        pending = {true, now + Config::startLeadUs};
    } else {
        applyLed("local");
    }
    if (radioReady) publish();
}
}
