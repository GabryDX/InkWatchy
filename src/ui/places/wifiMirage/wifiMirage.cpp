#include "defines.h"

#if WIFI_MIRAGE
#include "wifiMirage.h"

bool wifiMirageRunning = false;

enum WifiMirageMode : uint8_t
{
    MIRAGE_RICKROLL = 0,
    MIRAGE_TROLL = 1,
    MIRAGE_RANDOM = 2,
    MIRAGE_CUSTOM = 3
};

static WifiMirageMode currentMirageMode = MIRAGE_RICKROLL;

static const char *rickrollSsids[] = {
    "01 Never gonna give you up",
    "02 Never gonna let you down",
    "03 Never gonna run around",
    "04 and desert you",
    "05 Never gonna make you cry",
    "06 Never gonna say goodbye",
    "07 Never gonna tell a lie",
    "08 and hurt you",
    "09 We've known each other",
    "10 for so long",
    "11 Your heart's been aching",
    "12 but you're too shy to say it",
    "13 Inside we both know",
    "14 what's been going on",
    "15 We know the game",
    "16 and we're gonna play it"
};
static const int rickrollSsidCount = sizeof(rickrollSsids) / sizeof(rickrollSsids[0]);

static const char *trollSsids[] = {
    "FBI Surveillance Van #4",
    "Pretty Fly for a WiFi",
    "It Burns When IP",
    "Wu-Tang LAN",
    "404 Network Not Found",
    "Drop It Like It's Hotspot",
    "Tell My WiFi Love Her",
    "Free_Virus.exe",
    "Loading...",
    "Searching...",
    "Router? I Hardly Know Her",
    "Get Off My LAN",
    "No More Mr. WiFi",
    "Silence of the LANs",
    "Martin Router King",
    "Bill Wi the Science Fi"
};
static const int trollSsidCount = sizeof(trollSsids) / sizeof(trollSsids[0]);

#define MAX_CUSTOM_SSIDS 24
#define RANDOM_SSID_COUNT 16
#define MAX_MAC_POOL 24

static String customSsids[MAX_CUSTOM_SSIDS];
static int customSsidCount = 0;
static bool mirageActive = false;
static unsigned long mirageStartMs = 0;

static const uint8_t mirageChannels[] = {1, 6, 11};
static const int mirageChannelCount = sizeof(mirageChannels) / sizeof(mirageChannels[0]);

static uint8_t channelIndex = 0;
static uint16_t seqNum = 0;
static uint8_t macAddrs[MAX_MAC_POOL][6];

static uint8_t beaconPacket[128] = {
    /*  0 -  1 */ 0x80, 0x00,                         // Frame Control: Beacon
    /*  2 -  3 */ 0x00, 0x00,                         // Duration
    /*  4 -  9 */ 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, // Destination: Broadcast
    /* 10 - 15 */ 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, // Source MAC
    /* 16 - 21 */ 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, // BSSID
    /* 22 - 23 */ 0x00, 0x00,                         // Sequence Control
    /* 24 - 31 */ 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, // Timestamp
    /* 32 - 33 */ 0x64, 0x00,                         // Beacon Interval (100 TU)
    /* 34 - 35 */ 0x21, 0x04                          // Capability Info (ESS, Short Preamble)
};

static void generateRandomMacs()
{
    for (int i = 0; i < MAX_MAC_POOL; i++)
    {
        esp_fill_random(macAddrs[i], 6);
        // Locally administered, unicast MAC
        macAddrs[i][0] = (macAddrs[i][0] & 0xFE) | 0x02;
    }
}

static String generateRandomSsid()
{
    static const char charset[] = "abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789_-";
    int len = 8 + (esp_random() % 13);
    String s = "";
    s.reserve(len);
    for (int i = 0; i < len; i++)
    {
        s += charset[esp_random() % (sizeof(charset) - 1)];
    }
    return s;
}

static void loadCustomSsids()
{
    customSsidCount = 0;
    if (LittleFS.exists("/other/ssids.txt") == false)
    {
        debugLog("Custom SSID file /other/ssids.txt not found");
        return;
    }

    String content = fsGetString("ssids.txt", "", "/other/");
    int start = 0;
    int len = content.length();

    while (start < len && customSsidCount < MAX_CUSTOM_SSIDS)
    {
        int end = content.indexOf('\n', start);
        if (end == -1)
        {
            end = len;
        }
        String line = content.substring(start, end);
        line.trim();
        if (line.length() > 0)
        {
            if (line.length() > 32)
            {
                line = line.substring(0, 32);
            }
            customSsids[customSsidCount] = line;
            customSsidCount++;
        }
        start = end + 1;
    }
}

static void sendBeaconFrame(String ssid, int macIndex, uint8_t channel)
{
    uint8_t ssidLen = ssid.length();
    if (ssidLen > 32)
    {
        ssidLen = 32;
    }

    int idx = macIndex % MAX_MAC_POOL;
    memcpy(&beaconPacket[10], macAddrs[idx], 6);
    memcpy(&beaconPacket[16], macAddrs[idx], 6);

    seqNum = (seqNum + 1) & 0x0FFF;
    beaconPacket[22] = (seqNum << 4) & 0xFF;
    beaconPacket[23] = (seqNum >> 4) & 0xFF;

    int pos = 36;
    beaconPacket[pos++] = 0x00; // Tag: SSID parameter set
    beaconPacket[pos++] = ssidLen;
    memcpy(&beaconPacket[pos], ssid.c_str(), ssidLen);
    pos += ssidLen;

    static const uint8_t supportedRates[] = {0x01, 0x08, 0x82, 0x84, 0x8b, 0x96, 0x24, 0x30, 0x48, 0x6c};
    memcpy(&beaconPacket[pos], supportedRates, sizeof(supportedRates));
    pos += sizeof(supportedRates);

    beaconPacket[pos++] = 0x03; // Tag: DS Parameter Set
    beaconPacket[pos++] = 0x01;
    beaconPacket[pos++] = channel;

    esp_wifi_80211_tx(WIFI_IF_AP, beaconPacket, pos, false);
}

static String getModeLabel(WifiMirageMode mode)
{
    switch (mode)
    {
    case MIRAGE_RICKROLL:
        return "Rickroll";
    case MIRAGE_TROLL:
        return "Troll SSIDs";
    case MIRAGE_RANDOM:
        return "Random Chaos";
    case MIRAGE_CUSTOM:
        return "Custom";
    default:
        return "WiFi Mirage";
    }
}

static void launchMirageRickroll()
{
    currentMirageMode = MIRAGE_RICKROLL;
    switchWifiMirage();
}

static void launchMirageTroll()
{
    currentMirageMode = MIRAGE_TROLL;
    switchWifiMirage();
}

static void launchMirageRandom()
{
    currentMirageMode = MIRAGE_RANDOM;
    switchWifiMirage();
}

static void launchMirageCustom()
{
    currentMirageMode = MIRAGE_CUSTOM;
    switchWifiMirage();
}

void initWifiMirageMenu()
{
    entryMenu buttons[4];
    buttons[0] = {"Rickroll", "wifiIcon", launchMirageRickroll};
    buttons[1] = {"Troll SSIDs", "wifiIcon", launchMirageTroll};
    buttons[2] = {"Random Chaos", "wifiIcon", launchMirageRandom};
    buttons[3] = {"Custom", "wifiIcon", launchMirageCustom};
    initMenu(buttons, 4, MENU_WIFI_MIRAGE, 1);
}

void initWifiMirage()
{
    wifiMirageRunning = true;
    mirageActive = true;
    mirageStartMs = millis();
    debugLog("Executing initWifiMirage");

    if (currentMirageMode == MIRAGE_CUSTOM)
    {
        loadCustomSsids();
        if (customSsidCount == 0)
        {
            mirageActive = false;
            dis->fillScreen(SCWhite);
            simpleCenterText("No /other/ssids.txt");
            disUp(true);
            return;
        }
    }

    dis->fillScreen(SCWhite);
    simpleCenterText(String(MENU_WIFI_MIRAGE) + ": " + getModeLabel(currentMirageMode));
    disUp(true);

    turnOffWifiMinimal();
    WiFi.mode(WIFI_AP);
    setWifiCountryCode();
    generateRandomMacs();
    channelIndex = 0;
    seqNum = 0;
}

void loopWifiMirage()
{
    if (WIFI_MIRAGE_TIMEOUT_MS > 0 && (millis() - mirageStartMs >= WIFI_MIRAGE_TIMEOUT_MS))
    {
        debugLog("WiFi Mirage auto-stop timeout reached");
        switchBack();
        return;
    }

    resetSleepDelay();

    if (mirageActive == false)
    {
        delayTask(50);
        useButton();
        return;
    }

    uint8_t channel = mirageChannels[channelIndex];
    esp_wifi_set_channel(channel, WIFI_SECOND_CHAN_NONE);

    if (currentMirageMode == MIRAGE_RICKROLL)
    {
        for (int i = 0; i < rickrollSsidCount; i++)
        {
            sendBeaconFrame(String(rickrollSsids[i]), i, channel);
            delayTask(2);
        }
    }
    else if (currentMirageMode == MIRAGE_TROLL)
    {
        for (int i = 0; i < trollSsidCount; i++)
        {
            sendBeaconFrame(String(trollSsids[i]), i, channel);
            delayTask(2);
        }
    }
    else if (currentMirageMode == MIRAGE_RANDOM)
    {
        for (int i = 0; i < RANDOM_SSID_COUNT; i++)
        {
            sendBeaconFrame(generateRandomSsid(), i, channel);
            delayTask(2);
        }
    }
    else if (currentMirageMode == MIRAGE_CUSTOM)
    {
        for (int i = 0; i < customSsidCount; i++)
        {
            sendBeaconFrame(customSsids[i], i, channel);
            delayTask(2);
        }
    }

    channelIndex = (channelIndex + 1) % mirageChannelCount;
    delayTask(20);
    useButton();
}

void exitWifiMirage()
{
    debugLog("Executing exitWifiMirage");
    if (mirageActive == true)
    {
        turnOffWifiMinimal();
    }
    for (int i = 0; i < customSsidCount; i++)
    {
        customSsids[i] = "";
    }
    customSsidCount = 0;
    mirageActive = false;
    wifiMirageRunning = false;
}

#endif
