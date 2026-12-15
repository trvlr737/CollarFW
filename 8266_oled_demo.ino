/*
****************************************************************************************************************
*Require: 1. Text instructions don't load "Text Edit" and "Picture Edit"
*         2. Setup needs WiFI saved list and password table
*         3. Setup needs Radio buttons loaded and saved
*
* Select "NodeMCU (ESP-12E Module)" or Generic ESP8266 from "Tools"/"Board" dropdown.
* OTA Updates works using IDE 1.8.19 on Windows 11 
* 
* OTA upload of SPIFFS files
*   SPIFFS ALWAYS uploads the entire /data folder.
*   The /data folder must be compressed to a .bin file.
*     This is done using the Tools Dropdown and selecting "ESP Sketch Data Upload" option.
*     If the ESP is connected via the USB Port and correct COM port (COM 5) is selected, the .bin will be uploaded automactly.
*     If uploading via OTA, the .bin file must be selected. The .bin file will be located in 
*     either the /build folder, or C:\Users\trvlr\AppData\Local\Temp\arduino_build ### folder.
*     
*   If OTA update fails, should automatically roll back to previous version.
*   
*   For auto update Need: "8266_oled_demo.ino.nodemcu.bin" (firmware update) Created: Sketch→ Export Compiled Binary
*     Place it on your web server: "http://192.168.1.100/8266_oled_demo.ino.nodemcu.bin"
*     Place "firmware_version.txt" (containing current version number) at: 
*         http://192.168.1.100/firmware_version.txt
*     
*    For SPIFFS Update: "8266_oled_demo.mklittlefs.bin" Created: Tools→ ESP8266 LittleFS Data Upload
*    
*     
*     C:\OTA\
*     │
*     ├── 8266_oled_demo.ino.nodemcu.bin
*     ├── 8266_oled_demo.mklittlefs.bin
*     └── fs_version.txt
*
*       
* https://docs.arduino.cc/language-reference/
* 
* https://docs.arduino.cc/language-reference/en/variables/data-types/stringObject/Functions/indexOf/
* https://docs.arduino.cc/language-reference/en/variables/data-types/stringObject/Functions/substring/ 
* 
* Changing default SDA & SCL Pins: oled.init(26,27);
*   Use IO-numbers. oled.init(4,5) = SDA = IO4, SCL = IO5. 
*    Format: oled.init(SDA_pin, SCL_pin).
*    Place in void setup(), just prior to all other OLED commands.
* 
* Splash screen picture is determined by what's in SPIFFS. Load order =
*   Pineapple1.txt, Cross1.txt, Pumpkin Skull1.txt. 
*   Copyright is ONLY displayed when Pineapple1.txt is loaded.
*   
* Image Creator: https://alexgyver.github.io/Bitmaper/index/
*    Change "Process" to "8x Vertical Row"
*               or
* Bitmap created in ImageProcessor https://github.com/AlexGyver/imageProcessor
* 
* 
* Creating LINES in text
*       "L/30/40/60"
*       L = Line (y/x1/x2)
*       oled.fastLineH(0, 5, 10);       // horizontal line (y, x1, x2)
*       
* Creating SQUARES
*       "S/30/40/50/45/N"
*       S = Square
*       x0/y0/x1/y1/
*       N = NO FILL
*       F = FILL
*       C = Clear area
*       oled.rect(5, 35, 35, 60, OLED_STROKE);      // rectangle (x0, y0, x1, y1), "OLED_STROKE" = NO fill, Default = OLED_FILL
*
* ==========>********************<======================   
* =  All text displays are located Random Number       =
* =    6 and above.                                    =
* =    First 0 - 5 numbers are reserved for pictures.  =
* =                                                    =
* ======================================================    
*
* Cloudfare (https://dash.cloudflare.com/) controls latest update versoins.
*   When updating Spiffs, Firmware, or both, change version number there.
*   Firmware version ALSO needs to be changed in this code.
*   Spiffs verstion needs to be changed in E:\Ardunio\8266_oled_demo\data\FSVersion.txt.
*   New versions of the .bin files get uploaded to Github (https://github.com/trvlr737/CollarFW).
*   
*   "✓" = "&#10003;"
*   "⚠" = "&#9888;"
*   "x" = "&#10005;"
*   
*   == ESP8266 COLLAR OTA QUICK GUIDE ==
*
* 1. Update Version Number - Change SYSTEM_VERSION in the sketch.
*
* 2. Build Firmware - Sketch → Export Compiled Binary
*
* 3. Build Filesystem - Tools → ESP8266 LittleFS Data Upload (8266_oled_demo.mklittlefs.bin)
*     - Update /data/fs_version.txt  to latest version number.
*     
* 4. Create GitHub Release - Create tag: vX.X.X
*
* 5. Upload .bin Files to Release
*
* 6. Update Cloudflare Worker - version = X.X.X
*  
* 7. Deploy Worker
*   
*/

#include <ESP8266WiFi.h>
#include <ESP8266WebServer.h>
#include "OTA_Manager.h"
#include <LittleFS.h>
#include <Wire.h>
#include <GyverOLED.h>
#include <Updater.h>
#include <ESP8266HTTPClient.h>
#include <ESP8266httpUpdate.h>
#include <WiFiClientSecureBearSSL.h>
#include <ArduinoJson.h>
#include <EEPROM.h>
#include "ListPage.h"
#include "DisplayStructures.h"

#define FW_VERSION "V1.12.15.26.66" //"V1.11.26.26.66" "V1.12.13.26.66"

//#define OLED_IS_SH1106
#define OLED_IS_SSD1306

#define EEPROM_SIZE       8
#define EEPROM_OTA_STAGE  0

#define SDA_PIN          5 // 4  12
#define SCL_PIN          4 // 5  13
#define AP_MODE_PIN      12 //4  12

#define DISPLAY_TIME     5000UL

// Create a File object to manipulate your file
File myFile;

// File path
String myPictureFile = "/picture1.txt";
String myTextFile = "/text6.txt";

String mySetupFile = "/Setup.html";
String Setup_What_To_Display;
String Display_Left_Text = "Y";

// AP Mode
const char* AP_SSID       = "Collar";

// OTA Web Login
const char* OTA_USER      = "admin";
const char* OTA_PASS      = "Property of CA-C";
const char* OTA_INFO_URL  = "https://collar-fw.poi-tbird.workers.dev/?token=ABC123XYZ";

#define OLED_WIDTH 128
#define FONT_WIDTH 6      // GyverOLED default font character width

// const int WiFi_GPIO = 4;
int WiFi_GPIO_State = 1  ;
int number_of_text_rows = 7;
int Rand_Min = 0;
int Rand_Max = 12;
int prevRandomNumber = 0;
int otaPercent = -1;
int Selected_Row = 0;
bool Display_Text = false;
String File_Data_String;
String LoadFileName;
unsigned long randNumber;

char TB = 9;

enum OTAStage
{
    OTA_NONE          = 0,
    OTA_FW_INSTALLING = 1,
    OTA_FS_INSTALLING = 2,
    OTA_FW_PENDING    = 3,
    OTA_COMPLETE      = 4
};

uint8_t otaStage = OTA_NONE;

void startAP();

void handleFSUpload();
void handleFirmwareUpload();
void Checkbox_Save();
void Append_With_Values();
void Delete_Row();
void Text_List();
void connectToSavedWiFi();
void updateStarted();
void updateFinished();
void updateProgress(int current, int total);
void updateError(int err);
void showOTAProgress(const String& title, int percent);

void ShowWiFiSetup();
void SaveWiFiTable();

bool checkForFirmwareUpdate(const OTAInfo& ota);
bool checkForFilesystemUpdate(const OTAInfo& ota);

String getLocalFSVersion();

//=====================================================
// FUNCTION PROTOTYPES
//=====================================================

int CenterTextX(
    const String& text,
    uint8_t fontScale = 1,
    uint16_t oledWidth = 128
);

//=====================================================
// PARSE VERSION STRING
// Supports:
// V1.11.27.26.66
// 1.11.27.26.66
//=====================================================

bool parseVersion(String versionString, VersionInfo& version){
    versionString.trim();

    if (versionString.startsWith("V") || versionString.startsWith("v")){
        versionString.remove(0, 1);
    }

    int start = 0;

    for (int i = 0; i < 5; i++){
        int dot = versionString.indexOf('.', start);

        String token;

        if (dot < 0){
            token = versionString.substring(start);
        }else{
            token = versionString.substring(start, dot);
        }

        token.trim();

        if (token.length() == 0){
            return false;
        }

        version.part[i] = token.toInt();

        if (dot < 0){
            return (i == 4);
        }

        start = dot + 1;
    }

    return true;
}


bool getOTAInfo(OTAInfo& info){
    BearSSL::WiFiClientSecure client;
    client.setInsecure();

    HTTPClient http;

    if (!http.begin(client, OTA_INFO_URL)){
        Serial.println("OTA begin failed");
        return false;
    }

    int code = http.GET();

    if (code != HTTP_CODE_OK){
        Serial.printf("OTA HTTP Error %d\n", code);

        http.end();
        return false;
    }

    String payload = http.getString();

    http.end();

    DynamicJsonDocument doc(1024);

    DeserializationError err = deserializeJson(doc, payload);

    if (err){
        Serial.println("JSON Parse Failed");

        return false;
    }

    info.fwVersion = doc["version"].as<String>();

    info.fwURL = doc["firmware"].as<String>();

    info.fsVersion = doc["fsVersion"].as<String>();

    info.fsURL = doc["filesystem"].as<String>();

    return true;
} // bool getOTAInfo(OTAInfo& info)

//=====================================================
// COMPARE VERSIONS
//=====================================================

int compareVersions(const String& versionA, const String& versionB){
    VersionInfo a;
    VersionInfo b;

    if (!parseVersion(versionA, a)){
        Serial.println(
            "Invalid Version A"
        );

        return 0;
    }

    if (!parseVersion(versionB, b)){
        Serial.println(
            "Invalid Version B"
        );

        return 0;
    }

    for (int i = 0; i < 5; i++){
        if (a.part[i] > b.part[i]){
            return 1;
        }

        if (a.part[i] < b.part[i]){
            return -1;
        }
    }

    return 0;
} //int compareVersions(const String& versionA, const String& versionB)

//=====================================================
// SERVER VERSION NEWER?
//=====================================================

bool isNewerVersion(const String& serverVersion, const String& localVersion){
    return
        compareVersions(
            serverVersion,
            localVersion
        ) > 0;
}

//--------------------------------------------------
// OLED TYPE SELECTION
//--------------------------------------------------

#ifdef OLED_IS_SH1106
  GyverOLED<SH1106_128x64> oled(0x3C);
#else
  GyverOLED<SSD1306_128x64> oled(0x3C);
#endif

ESP8266WebServer server(80);

OTA_Manager ota(
    &server,
    &oled,
    AP_SSID,
    AP_MODE_PIN,
    FW_VERSION
);


bool AP_Mode = false;
bool fsUploadSuccess = false;
bool firmwareUploadSuccess = false;

unsigned long lastChange = 0;

String fileName;

//=====================================================
// OTA Authenticator
//=====================================================
bool authenticateOTA(){
    if (!server.authenticate(
            OTA_USER,
            OTA_PASS))
    {
        server.requestAuthentication();
        return false;
    }

    return true;
}

//=====================================================
// UNIVERSAL BITMAP PARSER
//=====================================================
//
// Accepts either:
//
//  0x12,0x34,0x56...
//
// or
//
//  {0x12,0x34,0x56...}
//
// Returns exactly 1024 bytes.
//
//=====================================================

bool parseBitmapData(String source, uint8_t* bitmap){
    memset(bitmap, 0, 1024);

    source.trim();

    source.replace("{", "");
    source.replace("}", "");
    source.replace("\r", "");
    source.replace("\n", "");

    int pos = 0;
    int count = 0;

    while (count < 1024){
        int comma = source.indexOf(',', pos);

        if (comma < 0){
            comma = source.length();
        }

        String hexByte = source.substring(pos, comma);

        hexByte.trim();

        if (hexByte.length()){
            bitmap[count++] = (uint8_t)strtol(hexByte.c_str(), nullptr, 16);
        }

        pos = comma + 1;

        if (pos >= source.length()){
            break;
        }
    }

    Serial.print("Bitmap bytes parsed: ");

    Serial.println(count);

    return (count == 1024);
} //bool parseBitmapData


//=====================================================
// LOAD BITMAP FILE
//=====================================================

bool loadBitmapFile(const String& filename, uint8_t* bitmap){
    File file =
        LittleFS.open(filename, "r");

    if (!file){
        Serial.print("Missing: ");
        Serial.println(filename);
        return false;
    }

    String data = file.readString();

    file.close();

    return parseBitmapData(
        data,
        bitmap
    );
}  //bool loadBitmapFile

//=====================================================
// LOAD BITMAP FROM WEB FORM
//=====================================================

bool loadBitmapFromWeb(uint8_t* bitmap){
    return parseBitmapData(server.arg("message"), bitmap);
}

//=====================================================
// Firmware Upload
//=====================================================

//=====================================================
// GET SERVER FIRMWARE VERSION
//=====================================================

//=====================================================
// CHECK FOR FIRMWARE UPDATE
//=====================================================

bool checkForFirmwareUpdate(const OTAInfo& ota){

    Serial.println();
    Serial.println("======================");
    Serial.println("Checking Firmware");
    Serial.println("======================");

    //--------------------------------------------------
    // Verify WiFi
    //--------------------------------------------------

    if (WiFi.status() != WL_CONNECTED){
        Serial.println("WiFi not connected");
        return false;
    }

    //--------------------------------------------------
    // Read OTA Information
    //--------------------------------------------------

    String serverVersion = ota.fwVersion;

    if (serverVersion.length() == 0){
        Serial.println("Unable to read firmware version");
        return false;
    }

    Serial.print("Local FW : ");
    Serial.println(FW_VERSION);

    Serial.print("Server FW: ");
    Serial.println(serverVersion);

    //--------------------------------------------------
    // Compare Versions
    //--------------------------------------------------

    int cmp = compareVersions(serverVersion, FW_VERSION);

    if (cmp <= 0){

        if (cmp == 0){
            Serial.println("Firmware already current");
        }else{
            Serial.println("Server firmware is older - update blocked");
        }

        return true;
    }

    //--------------------------------------------------
    // Update Available
    //--------------------------------------------------

    Serial.println("Firmware update available");

    Serial.print("Download URL: ");
    Serial.println(ota.fwURL);

    if (ota.fwURL.length() == 0){
        Serial.println("Firmware URL missing");
        return false;
    }

    //--------------------------------------------------
    // OTA Callbacks
    //--------------------------------------------------

    ESPhttpUpdate.onStart(updateStarted);

    ESPhttpUpdate.onEnd(updateFinished);

    ESPhttpUpdate.onProgress(updateProgress);

    ESPhttpUpdate.onError(updateError);

    ESPhttpUpdate.rebootOnUpdate(true);

    //--------------------------------------------------
    // Diagnostic Logging
    //--------------------------------------------------

    Serial.println();
    Serial.println("================================");
    Serial.println("FIRMWARE OTA DOWNLOAD");
    Serial.println("================================");

    Serial.print("Firmware Version = ");
    Serial.println(serverVersion);

    Serial.print("URL Length       = ");
    Serial.println(ota.fwURL.length());

    Serial.println("Firmware URL:");
    Serial.println(ota.fwURL);

    Serial.println();

    Serial.print("Heap Before OTA  = ");
    Serial.println(ESP.getFreeHeap());
    Serial.printf("RSSI = %d dBm\n", WiFi.RSSI());
    Serial.println();

    //--------------------------------------------------
    // Perform OTA Update
    //--------------------------------------------------

    BearSSL::WiFiClientSecure client;

    client.setInsecure();

    saveOTAStage(OTA_FW_INSTALLING);
Serial.println("Stopping AP before OTA");

server.stop();

WiFi.softAPdisconnect(true);

delay(1000);
    t_httpUpdate_return result = ESPhttpUpdate.update(client, ota.fwURL.c_str());

    //--------------------------------------------------
    // Process Result
    //--------------------------------------------------

    switch (result){

        case HTTP_UPDATE_FAILED:

            Serial.println();
            Serial.println("================================");
            Serial.println("OTA FAILED");
            Serial.println("================================");

            Serial.printf(
                "Error (%d): %s\n",
                ESPhttpUpdate.getLastError(),
                ESPhttpUpdate.getLastErrorString().c_str()
            );

            return false;

        case HTTP_UPDATE_NO_UPDATES:

            Serial.println();
            Serial.println("No Updates Available");

            return true;

        case HTTP_UPDATE_OK:

            Serial.println();
            Serial.println("Firmware Updated Successfully");

            return true;
    }

    Serial.println("Unexpected OTA return value");

    return false;

} // checkForFirmwareUpdate()

//=====================================================
// WIFI SETUP PAGE
//=====================================================

void ShowWiFiSetup(){
    String html;

    html += "<html>";
    html += "<head>";

    html += "<title>WiFi Setup</title>";

    html +=
    "<style>"
    "table{border-collapse:collapse;margin:auto;}"
    "th,td{border:1px solid black;padding:4px;}"
    "input{width:180px;}"
    "</style>";

    html += "</head><body>";

    html +=
    "<h2 style='text-align:center'>"
    "WiFi Networks"
    "</h2>";

    html +=
    "<form action='/SaveWiFiTable' "
    "method='POST'>";

    html += "<table>";

    html +=
    "<tr>"
    "<th>SSID</th>"
    "<th>Password</th>"
    "</tr>";

    if (!LittleFS.exists("/WIFI.txt")){
      File f = LittleFS.open("/WIFI.txt", "w");

      if (f){
        f.println("SSID\tPASSWORD");
        f.close();
      }
    }

    File file = LittleFS.open("/WIFI.txt", "r");

    int row = 0;

    if (file){
        file.readStringUntil('\n'); // skip header

        while (file.available()){
            String line =
                file.readStringUntil('\n');

            line.replace("\r","");

            if (line.length()==0)
                continue;

            int tab = line.indexOf('\t');

            if (tab < 0)
                continue;

            String ssid = line.substring(0,tab);

            String pass = line.substring(tab+1);

            html += "<tr>";

            html +=
            "<td>"
            "<input name='ssid" +
            String(row) +
            "' value='" +
            ssid +
            "'>"
            "</td>";

            html +=
            "<td>"
            "<input name='pass" +
            String(row) +
            "' value='" +
            pass +
            "'>"
            "</td>";

            html += "</tr>";

            row++;
        }

        file.close();
    }

    //--------------------------------------------------
    // Add 5 empty rows
    //--------------------------------------------------

    for (int i=0;i<5;i++){
        html += "<tr>";

        html +=
        "<td>"
        "<input name='ssid" +
        String(row) +
        "'>"
        "</td>";

        html +=
        "<td>"
        "<input name='pass" +
        String(row) +
        "'>"
        "</td>";

        html += "</tr>";

        row++;
    }

    html += "</table>";

    html +=
    "<input type='hidden' "
    "name='rows' value='" +
    String(row) +
    "'>";

    html +=
    "<br><center>"
    "<button type='submit'>"
    "Save WiFi List"
    "</button>"
    "</center>";

    html +=
    "<br><center>"
    "<a href='/'>RETURN to LIST</a>"
    "</center>";

    html += "</form></body></html>";

    server.send(200, "text/html", html);
}

//=====================================================
// WIFI Stage from EEPROM
//=====================================================
void saveOTAStage(uint8_t stage){
    EEPROM.begin(EEPROM_SIZE);

    EEPROM.write(EEPROM_OTA_STAGE, stage);

    EEPROM.commit();

    EEPROM.end();

    Serial.printf("EEPROM OTA Stage Saved = %u\n", stage);
}

uint8_t loadOTAStage(){
    EEPROM.begin(EEPROM_SIZE);

    uint8_t stage = EEPROM.read(EEPROM_OTA_STAGE);

    EEPROM.end();

    return stage;
}


//=====================================================
// SAVE WIFI TABLE
//=====================================================

void SaveWiFiTable(){
    int rows = server.arg("rows").toInt();

    String output;

    output += "SSID\tPASSWORD\r\n";

    for(int i=0;i<rows;i++){
        String ssid = server.arg("ssid" + String(i));

        String pass = server.arg("pass" + String(i));

        ssid.trim();
        pass.trim();

        if (ssid.length()==0)
            continue;

        output += ssid + "\t" + pass + "\r\n";
    }

    File file = LittleFS.open("/WIFI.txt", "w");

    if(!file){
        server.send(500, "text/plain", "Unable to save WIFI.txt");
        return;
    }

    file.print(output);

    file.close();

    server.sendHeader("Location", "/WiFiSetup");

    server.send(302, "text/plain", "");
} //void SaveWiFiTable()

/* --- May be needed later for debugging ---
void ensureAPRunning(){

    if (WiFi.softAPIP() == IPAddress(0,0,0,0)){
        Serial.println("AP LOST - RESTARTING");

        WiFi.mode(WIFI_AP_STA);

        WiFi.softAP(AP_SSID, "", 1, false, 4);

        delay(250);
    }
}
*/

//=====================================================
// CONNECT USING WIFI.TXT
//=====================================================

void connectToSavedWiFi(){

    //--------------------------------------------------
    // Ensure WiFi Radio Awake
    //--------------------------------------------------

    WiFi.forceSleepWake();
    delay(500);

    //--------------------------------------------------
    // Ensure AP + STA Mode
    //--------------------------------------------------

    WiFi.mode(WIFI_AP_STA);
    delay(250);

    //--------------------------------------------------
    // Keep AP Running
    //--------------------------------------------------

    WiFi.softAP(AP_SSID, "", 1, false, 4);
    delay(500);

    Serial.println();
    Serial.println("================================");
    Serial.println("CONNECT TO SAVED WIFI");
    Serial.println("================================");

    //--------------------------------------------------
    // Scan Networks First
    //--------------------------------------------------

    Serial.println("Scanning WiFi Networks...");

    int networkCount = WiFi.scanNetworks();

    Serial.printf("Found %d WiFi Networks\n", networkCount);

    //--------------------------------------------------
    // Open WIFI.txt
    //--------------------------------------------------

    File file = LittleFS.open("/WIFI.txt", "r");

    if (!file){
        Serial.println("WIFI.txt Missing");
        return;
    }

    //--------------------------------------------------
    // Skip Header
    //--------------------------------------------------

    file.readStringUntil('\n');

    //--------------------------------------------------
    // Try Each Saved Network
    //--------------------------------------------------

    while (file.available()){

        String line =
            file.readStringUntil('\n');

        line.replace("\r", "");

        int tab = line.indexOf('\t');

        if (tab < 0)
            continue;

        String ssid =
            line.substring(0, tab);

        String pass =
            line.substring(tab + 1);

        ssid.trim();
        pass.trim();

        if (ssid.length() == 0)
            continue;

        //--------------------------------------------------
        // Skip SSID if not found in scan
        //--------------------------------------------------

        bool found = false;

        for (int i = 0; i < networkCount; i++){

            if (WiFi.SSID(i) == ssid){
                found = true;
                break;
            }
        }

        if (!found){

            Serial.printf("Skipping [%s] - Not Visible\n", ssid.c_str());

            continue;
        }

        //--------------------------------------------------
        // Diagnostics
        //--------------------------------------------------

        Serial.println();

        Serial.printf(
            "Trying SSID=[%s] PASS_LEN=%d\n",
            ssid.c_str(),
            pass.length()
        );

        showWiFiConnectScreen(ssid);

        //--------------------------------------------------
        // Disconnect Previous Attempt
        //--------------------------------------------------

//        WiFi.disconnect();
        delay(250);

        //--------------------------------------------------
        // Connect
        //--------------------------------------------------

        WiFi.begin(ssid.c_str(), pass.c_str());

        unsigned long start = millis();

         while (WiFi.status() != WL_CONNECTED && millis() - start < 5000){
            delay(250);
            yield();
        }

        Serial.println();

        //--------------------------------------------------
        // Connected
        //--------------------------------------------------

        if (WiFi.status() == WL_CONNECTED){

            Serial.println("CONNECTED");

            Serial.printf("STA IP = %s\n", WiFi.localIP().toString().c_str());

            Serial.printf("RSSI = %d dBm\n", WiFi.RSSI());           

            //--------------------------------------------------
            // OLED
            //--------------------------------------------------

            oled.clear();

            oled.setCursorXY(CenterTextX("WiFi Connected to", 1), 10);

            oled.print("WiFi Connected to");

            oled.setCursorXY(CenterTextX(ssid, 1), 30);

            oled.print(ssid);

            oled.update();

            file.close();

            return;
        }

        Serial.printf("FAILED: %s Status=%d\n", ssid.c_str(), WiFi.status());
    }

    //--------------------------------------------------
    // No WiFi Connected
    //--------------------------------------------------

    file.close();

    WiFi.disconnect();

    delay(100);

    WiFi.mode(WIFI_AP_STA);

    WiFi.softAP(AP_SSID);

    delay(500);

    Serial.println();
    Serial.println("No saved WiFi connected");

    oled.clear();

    oled.setCursorXY(CenterTextX("Cannot Connect",1), 20);

    oled.print("Cannot Connect");

    oled.setCursorXY(CenterTextX("Starting AP", 1), 40);

    oled.print("Starting AP");

    oled.update();
} // void connectToSavedWiFi()

//=====================================================
// GET LOCAL LITTLEFS VERSION
//=====================================================

String getLocalFSVersion(){
    File f = LittleFS.open("/FSVersion.txt", "r");

    if (!f){
        Serial.println("FSVersion.txt missing");
        return "";
    }

    String ver = f.readString();

    ver.trim();

    f.close();

    return ver;
}

//=====================================================
// CHECK FOR LITTLEFS UPDATE
//=====================================================

bool checkForFilesystemUpdate(const OTAInfo& ota){
    Serial.println();
    Serial.println("Checking LittleFS FW_VERSION");

    String serverVersion = ota.fsVersion;

    if (serverVersion.length() == 0){
        Serial.println("Unable to read FS version");
        return false;
    }

    String localVersion = getLocalFSVersion();

    if (localVersion.length() == 0){
        Serial.println("Unable to read local FS version"
        );
        return false;
    }

    Serial.print("Current FS: ");
    Serial.println(localVersion);

    Serial.print("Server FS : ");
    Serial.println(serverVersion);

    if (serverVersion == localVersion){
        Serial.println("LittleFS already current");
        return true;
    }

    if (ota.fsURL.length() == 0){
        Serial.println("LittleFS URL Missing");

        return false;
    }

    Serial.println("Updating LittleFS");

    BearSSL::WiFiClientSecure client;
    client.setInsecure();

    ESPhttpUpdate.onStart([]() {

        Serial.println("FS OTA Start");
        showOTAProgress("Updating Data Files", 0);
    });

    ESPhttpUpdate.onEnd([]() {

      Serial.println("FS OTA End");

      oled.clear();

      oled.setScale(1);

      oled.setCursorXY(CenterTextX("Data Files", 1), 18);
      oled.print("Data Files");

      oled.setCursorXY(CenterTextX("Installing...", 1), 38);
      oled.print("Installing...");

      oled.update();
    });

    ESPhttpUpdate.onProgress([](int cur, int total){

        if (total <= 0)
            return;

        static int lastPercent = -1;

        int percent = (int)(((uint32_t)cur * 100UL) / (uint32_t)total);

        if (percent == lastPercent)
            return;

        lastPercent = percent;

        Serial.printf("LittleFS OTA: %d%%\n", percent);

        showOTAProgress("Downloading Data Files", percent);
    });

    ESPhttpUpdate.onError([](int err) {
        Serial.printf("OTA Error: %d\n", err);
    });

    saveOTAStage(OTA_FS_INSTALLING);

    t_httpUpdate_return result = ESPhttpUpdate.updateFS(client, ota.fsURL.c_str());

    switch(result){
        case HTTP_UPDATE_FAILED:

            Serial.printf(
                "FS Update Failed (%d): %s\n",
                ESPhttpUpdate.getLastError(),
                ESPhttpUpdate.getLastErrorString().c_str()
            );

            return false;

        case HTTP_UPDATE_OK:

          Serial.println("LittleFS Updated");

          oled.clear();
          oled.setScale(1);

          oled.setCursorXY(CenterTextX("Data Files", 1),  18);
          oled.print("Data Files");

          oled.setCursorXY(CenterTextX("Complete", 1), 38);
          oled.print("Complete");

          oled.update();

          delay(3000);

          ESP.restart();

          return true;

        case HTTP_UPDATE_NO_UPDATES:

            Serial.println("No FS Updates");
            return true;
    }

    return false;
} //bool checkForFilesystemUpdate()

void showWiFiConnectScreen(const String& ssid){
    oled.clear();

    oled.setScale(1);

    String msg = "Trying WiFi";
    
    oled.setCursorXY(CenterTextX(msg, 1), 10);
    oled.print(msg);
   
    oled.setCursorXY(CenterTextX(ssid, 1), 30);
    oled.print(ssid);

    oled.update();
}

void handleFirmwareUpload(){
    HTTPUpload& upload = server.upload();

    if (upload.status == UPLOAD_FILE_START){
        firmwareUploadSuccess = false;

        uint32_t maxSketchSpace = (ESP.getFreeSketchSpace() - 0x1000) & 0xFFFFF000;

        if (!Update.begin(maxSketchSpace)){
            Update.printError(Serial);
        }
    }else if (upload.status == UPLOAD_FILE_WRITE){
        size_t written = Update.write(upload.buf, upload.currentSize);
        static uint32_t lastPercent = 0;

        uint32_t percent = (Update.progress() * 100ULL) / Update.size();

        if (percent != lastPercent){
            lastPercent = percent;
            Serial.printf("OTA Progress: %u%%\n", percent);
        }

        if (written != upload.currentSize){
            firmwareUploadSuccess = false;
            Update.printError(Serial);
        }
    }else if (upload.status == UPLOAD_FILE_END){
        if (Update.end(true)){
            firmwareUploadSuccess = true;

            Serial.println("Firmware Update OK");
        }else{
            firmwareUploadSuccess = false;

            Update.printError(Serial);
        }
    }else if (upload.status == UPLOAD_FILE_ABORTED){
        firmwareUploadSuccess = false;

        Update.end();

        Serial.println(
            "Firmware Upload Aborted"
        );
    }
} //void handleFirmwareUpload()

void updateStarted(){
    Serial.println();
    Serial.println("HTTP OTA Update Started");

    showOTAProgress("Downloading FW", 0);
}

void updateFinished(){

    Serial.println();
    Serial.println("HTTP OTA Update Finished");

    oled.clear();

    oled.setScale(1);

    oled.setCursorXY(CenterTextX("Firmware", 1), 18);
    oled.print("Firmware");

    oled.setCursorXY(CenterTextX("Installing...", 1), 38);
    oled.print("Installing...");

    oled.update();

    yield();
}

void updateProgress(int current, int total){
    if (total <= 0)
        return;

    static int lastPercent = -1;

    int percent = (int)(((uint32_t)current * 100UL) / (uint32_t)total);

    if (percent == lastPercent)
        return;

    lastPercent = percent;

    Serial.printf("OTA Progress: %d%%\n", percent);

    showOTAProgress("Downloading FW", percent);
} // void updateProgress(int current, int total)


void updateError(int err){
    Serial.printf("OTA Error[%d]: %s\n", err, ESPhttpUpdate.getLastErrorString().c_str());
}

//=====================================================
// SPLASH SCREEN
//=====================================================

void showSplashScreen(){
    uint8_t bitmap[1024];

    enum SplashType{PINEAPPLE, CROSS, PUMPKIN};

    SplashType splash;

    if (loadBitmapFile("/Pineapple1.txt", bitmap)){
        splash = PINEAPPLE;
    }else if (loadBitmapFile("/Cross1.txt", bitmap)){
        splash = CROSS;
    }else if (loadBitmapFile("/Pumpkin Skull1.txt", bitmap)){
        splash = PUMPKIN;
    }else{
        return;
    }

    oled.clear();
    oled.drawBitmap(0, 0, bitmap, 128, 64, BITMAP_NORMAL, BUF_REPLACE);

     // Copyright ONLY for Pineapple
    if (splash == PINEAPPLE){
        String msg = "Copyright 2025";
        int x = (128 - (msg.length() * 6)) / 2;

        oled.setScale(1);
        oled.setCursorXY(x, 54);
        oled.print(msg);
    }

    oled.update();
    delay(7000);
} //void showSplashScreen

//=====================================================
// LITTLEFS OTA UPLOAD
//=====================================================

void handleFSUpload(){
    static uint32_t lastPercent = 0;

    HTTPUpload& upload = server.upload();

    if (upload.status == UPLOAD_FILE_START){
        fsUploadSuccess = false;
        lastPercent = 0;

        Serial.println("LittleFS Upload Start");

        if (!Update.begin(ESP.getFreeSketchSpace(), U_FS)){
            Update.printError(Serial);
        }
    }else if (upload.status == UPLOAD_FILE_WRITE){
        size_t written = Update.write(upload.buf, upload.currentSize);

        if (Update.size() > 0){
            uint32_t percent = (Update.progress() * 100ULL) / Update.size();

            if (percent != lastPercent){
                lastPercent = percent;

                Serial.printf("LittleFS OTA: %u%%\n", percent);
            }
        }

        if (written != upload.currentSize){
            fsUploadSuccess = false;

            Update.printError(Serial);
        }
    }else if (upload.status == UPLOAD_FILE_END){
        if (Update.end(true)){
            fsUploadSuccess = true;

            Serial.println("LittleFS Update OK");

            Serial.printf("Bytes Written: %u\n", upload.totalSize);
        }else{
            fsUploadSuccess = false;

            Update.printError(Serial);
        }
    }else if (upload.status == UPLOAD_FILE_ABORTED){
        fsUploadSuccess = false;

        Update.end();

        Serial.println("LittleFS Upload Aborted");
    }
} //void handleFSUpload()

//=====================================================
// AP MODE (OTA)
//=====================================================
void handleLogout(){
    server.sendHeader("WWW-Authenticate", "Basic realm=\"OTA\"");
    server.send(401, "text/plain", "Logged Out");
}

//--------------------------------------------------
// WIFI Update Status Page
//--------------------------------------------------
void ShowUpdatePage(
    const String& status,
    const String& message,
    const String& icon,
    const String& iconColor,
    const String& iconBg,
    bool showInstallButton = false
)
{
    Serial.println("ENTER ShowUpdatePage");

// delay(500);
// yield();
    File f = LittleFS.open("/UpdateStatus.html", "r");

    if (!f){
        yield();
        delay(100);
        server.send(404, "text/plain", "UpdateStatus.html missing");
        return;
    }

    String html = f.readString();

    f.close();

    //--------------------------------------------------
    // Standard Replacements
    //--------------------------------------------------

    html.replace("%STATUS%", status);

    html.replace("%MESSAGE%", message);

    html.replace("%ICON%", icon);

    html.replace("%ICON_COLOR%", iconColor);

    html.replace("%ICON_BG%", iconBg);

    html.replace("%FW_VERSION%", FW_VERSION);

    html.replace("%FS_VERSION%", getLocalFSVersion());

    //--------------------------------------------------
    // Determine IP Address
    //--------------------------------------------------

    String ipAddress;

    if (WiFi.status() == WL_CONNECTED){
        ipAddress = WiFi.localIP().toString();
    }
    else{
        ipAddress = WiFi.softAPIP().toString();
    }

    html.replace("%IP%", ipAddress);

    //--------------------------------------------------
    // Install Updates Button
    //--------------------------------------------------

    if (showInstallButton){

      html.replace(
        "%INSTALL_BUTTON%",
        "<a class='button' "
        "id='installButton' "
        "style='background:#16a34a;' "
        "href='#' "
        "onclick=\""
        "showUpdateDialog();"
        "return false;"
        "\">"
        "Install Updates"
        "</a>"
      );
    }else{
      html.replace("%INSTALL_BUTTON%", "");
    }

    //--------------------------------------------------
    // Auto Redirect to Text List After Success
    //--------------------------------------------------

    if (status == "Updates Installed"){
        html.replace(
          "%AUTO_REDIRECT%",
          "<script>"
          "setTimeout(function(){"
          "window.location.href='/'"
          ";},5000);"
          "</script>"
        );
    }else{
        html.replace("%AUTO_REDIRECT%", "");
    }

    //--------------------------------------------------
    // Send Page
    //--------------------------------------------------

    Serial.println("Sending page...");

server.send(200, "text/html", html);

Serial.println("Page sent.");

}  //void ShowUpdatePage

void startAP(){
    //--------------------------------------------------
    // Application Routes
    //--------------------------------------------------
    server.on("/WiFiSetup", HTTP_GET, ShowWiFiSetup);
    server.on("/SaveWiFiTable", HTTP_POST, SaveWiFiTable);
    server.on("/logout", HTTP_GET, handleLogout);
    server.on("/", [](){
      ShowTextListPage();
    });

    server.on("/Save_Check_Boxes", Checkbox_Save);
    
    server.on("/Edit", Append_With_Values);    

    server.on("/update", HTTP_GET, [](){
      if (!authenticateOTA())
        return;

      File f = LittleFS.open("/Update.html", "r");

      if (!f){
          server.send(404, "text/plain", "Update.html missing");
        return;
      }

      String html = f.readString();

      f.close();

      FSInfo fs;
      LittleFS.info(fs);

      html.replace("%DEVICE%", "Collar");

      html.replace("%VERSION%", FW_VERSION);

      html.replace("%HEAP%", String(ESP.getFreeHeap() / 1024) + " KB");

      html.replace("%SPIFFS%", String(fs.usedBytes / 1024) + "/" + String(fs.totalBytes / 1024) + " KB");

      html.replace("%OTA%", String(ESP.getFreeSketchSpace() / 1024) + " KB");

      html.replace("%IP%", WiFi.softAPIP().toString());

      server.send(200, "text/html", html);
    }); // server.on("/update", HTTP_GET, []()

    server.on("/InstallUpdates", HTTP_GET, [](){

    //--------------------------------------------------
    // Ensure WiFi Connection
    //--------------------------------------------------

    if (WiFi.status() != WL_CONNECTED){
        connectToSavedWiFi();
    }

    if (WiFi.status() != WL_CONNECTED){
        ShowUpdatePage(
            "WiFi Failed",
            "Unable to connect to saved WiFi.",
            "X",
            "#dc2626",
            "#fee2e2"
        );

        return;
    }

    //--------------------------------------------------
    // Fetch OTA Information ONCE
    //--------------------------------------------------

    OTAInfo ota;

    if (!getOTAInfo(ota)){
        ShowUpdatePage(
            "Update Server Error",
            "Unable to contact update server.",
            "X",
            "#dc2626",
            "#fee2e2"
        );

        return;
    }

    //--------------------------------------------------
    // Determine Required Updates
    //--------------------------------------------------

    bool fwNeeded = false;
    bool fsNeeded = false;

    String localFS =
        getLocalFSVersion();

    if (ota.fwVersion.length() > 0){
        fwNeeded =
            isNewerVersion(
                ota.fwVersion,
                FW_VERSION
            );
    }

    if (localFS.length() > 0 && ota.fsVersion.length() > 0){
      fsNeeded = compareVersions(ota.fsVersion, localFS) > 0;
    }

    //--------------------------------------------------
    // Diagnostics
    //--------------------------------------------------

    Serial.println();
    Serial.println("===== INSTALL UPDATES =====");

    Serial.print("Local FW : ");
    Serial.println(FW_VERSION);

    Serial.print("Server FW: ");
    Serial.println(ota.fwVersion);

    Serial.print("Local FS : ");
    Serial.println(localFS);

    Serial.print("Server FS: ");
    Serial.println(ota.fsVersion);

    Serial.print("FW Needed: ");
    Serial.println(fwNeeded);

    Serial.print("FS Needed: ");
    Serial.println(fsNeeded);

    //--------------------------------------------------
    // Nothing To Install
    //--------------------------------------------------

    if (!fwNeeded && !fsNeeded){
        ShowUpdatePage(
            "System Up To Date",
            "No firmware or filesystem updates are required.",
            "&#10003;",
            "#16a34a",
            "#dcfce7"
        );

        return;
    }

    //--------------------------------------------------
    // Install LittleFS First
    //--------------------------------------------------

    if (fsNeeded){

    //--------------------------------------------------
    // If BOTH updates are needed,
    // remember firmware must be installed
    // after the filesystem reboot.
    //--------------------------------------------------

      if (fwNeeded){
        saveOTAStage(OTA_FW_PENDING);
      }

      Serial.println("Installing LittleFS Update");

      if (!checkForFilesystemUpdate(ota)){
        ShowUpdatePage(
            "Filesystem Update Failed",
            "Unable to install LittleFS update.",
            "X",
            "#dc2626",
            "#fee2e2"
        );

        return;
      }
      
        //--------------------------------------------------
        // updateFS() normally reboots automatically.
        // If reboot occurs here the firmware update
        // will happen on the next update cycle.
        //--------------------------------------------------
    }

    //--------------------------------------------------
    // Install Firmware
    //--------------------------------------------------

    if (fwNeeded){

      Serial.println("Installing Firmware Update");

      if (!checkForFirmwareUpdate(ota))    {
        ShowUpdatePage(
            "Firmware Update Failed",
            "Unable to install firmware update.",
            "X",
            "#dc2626",
            "#fee2e2"
        );

        return;
      }
    } //if (fwNeeded)

    //--------------------------------------------------
    // Success
    //--------------------------------------------------

          ShowUpdatePage(
              "Updates Installed",
              "Firmware and/or filesystem updates completed successfully.",
              "&#10003;",
              "#16a34a",
              "#dcfce7"
          );

      }); //server.on("/InstallUpdates


      server.on("/spiffs", HTTP_POST, [](){
          if (!authenticateOTA())
            return;

          bool success = !Update.hasError();

          server.send(success ? 200 : 500, "text/plain", success ? "OK" : "FAIL");

          if (success){
            delay(1000);
            ESP.restart();
          }
        },

        handleFSUpload
      );

      server.on("/update", HTTP_POST, [](){
          if (!authenticateOTA())
            return;

          bool success = !Update.hasError();

          server.send(success ? 200 : 500, "text/plain", success ? "OK" : "FAIL");

          if (success){
            delay(1000);
            ESP.restart();
          }
        },

        handleFirmwareUpload
      );

    //==================================================
    // QUICK LOADING PAGE
    //==================================================

    server.on("/CheckUpdates", HTTP_GET, [](){

        String html =
        "<!DOCTYPE html>"
        "<html>"
        "<head>"
        "<meta name='viewport' content='width=device-width, initial-scale=1'>"
        "<title>Checking Updates</title>"
        "</head>"
        "<body style='font-family:Arial;text-align:center;padding-top:60px;'>"

        "<h2>Checking for Updates...</h2>"
        "<p>Please wait...</p>"

        "<div id='status'></div>"

        "<script>"

        "fetch('/CheckUpdates_Run')"

        ".then(function(response){"
        "  return response.text();"
        "})"

        ".then(function(html){"
        "  document.open();"
        "  document.write(html);"
        "  document.close();"
        "})"

        ".catch(function(error){"

        "  document.getElementById('status').innerHTML="

        "    '<h3>Connection Lost</h3>'"

        "    + '<p>Your computer is no longer connected to the Collar.</p>'"

        "    + '<p>Reconnect to the WiFi network named <b>Collar</b>, then press Retry.</p>'"

        "    + '<button onclick=\"location.reload()\">Retry</button>'});"
        "</script></body></html>";

        server.send(200, "text/html", html);

    }); // server.on("/CheckUpdates")


//==================================================
// ACTUAL OTA CHECK
//==================================================

server.on("/CheckUpdates_Run", HTTP_GET, [](){

    //--------------------------------------------------
    // Diagnostics
    //--------------------------------------------------

    Serial.println();
    Serial.println("===== CHECK UPDATES START =====");

    Serial.printf("Mode=%d\n", WiFi.getMode());

    Serial.printf("Status=%d\n", WiFi.status());

    Serial.printf("AP IP=%s\n", WiFi.softAPIP().toString().c_str());

    //--------------------------------------------------
    // Connect WiFi if Needed
    //--------------------------------------------------

    if (WiFi.status() != WL_CONNECTED){
        connectToSavedWiFi();
    }

    //--------------------------------------------------
    // WiFi Failed
    //--------------------------------------------------

    if (WiFi.status() != WL_CONNECTED){
        ShowUpdatePage(
            "WiFi Connection Failed",
            "Unable to connect using any saved WiFi network.",
            "X",
            "#dc2626",
            "#fee2e2"
        );

        return;
    }

    //--------------------------------------------------
    // Read OTA Information ONCE
    //--------------------------------------------------

    OTAInfo ota;

    if (!getOTAInfo(ota)){
        ShowUpdatePage(
            "Update Server Error",
            "Unable to contact firmware update server.",
            "X",
            "#dc2626",
            "#fee2e2"
        );

        return;
    }

    //--------------------------------------------------
    // Diagnostics
    //--------------------------------------------------

    Serial.println();
    Serial.println("===== OTA INFO =====");

    Serial.print("Server FW : ");
    Serial.println(ota.fwVersion);

    Serial.print("Server URL: ");
    Serial.println(ota.fwURL);

    Serial.print("Server FS : ");
    Serial.println(ota.fsVersion);

    Serial.print("FS URL    : ");
    Serial.println(ota.fsURL);

    //--------------------------------------------------
    // Local Versions
    //--------------------------------------------------

    String localFS = getLocalFSVersion();

    bool fwNeeded = false;
    bool fsNeeded = false;

    //--------------------------------------------------
    // Firmware Check
    //--------------------------------------------------

    if (ota.fwVersion.length() > 0){
        fwNeeded =
            isNewerVersion(
                ota.fwVersion,
                FW_VERSION
            );
    }

    //--------------------------------------------------
    // Filesystem Check
    //--------------------------------------------------

    if (localFS.length() > 0 &&
        ota.fsVersion.length() > 0){
        fsNeeded =
            compareVersions(
                ota.fsVersion,
                localFS
            ) > 0;
    }

    //--------------------------------------------------
    // Diagnostics
    //--------------------------------------------------

    Serial.println();

    Serial.print("Local FW : ");
    Serial.println(FW_VERSION);

    Serial.print("Server FW: ");
    Serial.println(ota.fwVersion);

    Serial.print("Local FS : ");
    Serial.println(localFS);

    Serial.print("Server FS: ");
    Serial.println(ota.fsVersion);

    //--------------------------------------------------
    // No Updates
    //--------------------------------------------------

    if (!fwNeeded && !fsNeeded){
        ShowUpdatePage(
            "System Up To Date",
            "No updates need to be installed.",
            "&#10003;",
            "#16a34a",
            "#dcfce7"
        );

        return;
    }

    //--------------------------------------------------
    // Both Updates
    //--------------------------------------------------

    if (fwNeeded && fsNeeded){
        ShowUpdatePage(
            "Updates Available",
            "Firmware and LittleFS updates are available.",
            "!",
            "#d97706",
            "#fef3c7",
            true
        );

        return;
    }

    //--------------------------------------------------
    // Filesystem Only
    //--------------------------------------------------

    if (fsNeeded){
        ShowUpdatePage(
            "Data File Update Found",
            "A newer Data File update is available.",
            "!",
            "#d97706",
            "#fef3c7",
            true
        );

        return;
    }

    //--------------------------------------------------
    // Firmware Only
    //--------------------------------------------------

    if (fwNeeded){
        ShowUpdatePage(
            "Firmware Update Found",
            "A newer firmware version is available.",
            "!",
            "#d97706",
            "#fef3c7",
            true
        );

        return;
    }

    //--------------------------------------------------
    // Fallback
    //--------------------------------------------------

    ShowUpdatePage(
        "System Up To Date",
        "No firmware or filesystem updates were found.",
        "&#10003;",
        "#16a34a",
        "#dcfce7"
    );

  }); // server.on("/CheckUpdates_Run")

    server.serveStatic("/", LittleFS, "/");
    
    ota.start();

} //void startAP

//=====================================================
// TEXT LIST
//=====================================================
void Text_List(){
    ShowTextListPage();
}

//=====================================================
// SPLIT TAB DELIMITED STRING
//=====================================================

int splitTabs(const String& line, String fields[], int maxFields){
    int count = 0;
    int start = 0;

    while (start < line.length() && count < maxFields){
        
        int tabPos = line.indexOf('\t', start);

        if (tabPos < 0){
            fields[count++] = line.substring(start);

            break;
        }

        fields[count++] = line.substring(start, tabPos);

        start = tabPos + 1;
    }

    return count;
} // int splitTabs(const String& line, String fields[], int maxFields)

//=====================================================
// PARSE ONE DISPLAY ROW
//=====================================================

bool parseDisplayRow(const String& rowText, DisplayRow& row){
    String tokens[40];

    int count = splitTabs(rowText, tokens, 40);

    if (count < 28){
        Serial.println( "Invalid row format");

        return false;
    }

    row.field[1].x = tokens[0];
    row.field[1].y = tokens[1];
    row.field[1].mag = tokens[2];
    row.field[1].clearScreen = tokens[3];

    row.words = constrain(tokens[4].toInt(), 1, 4);

    row.field[1].delaySec = tokens[5];
    row.field[1].graphic = tokens[6];

    row.field[2].x = tokens[7];
    row.field[2].y = tokens[8];
    row.field[2].mag = tokens[9];
    row.field[2].clearScreen = tokens[10];
    row.field[2].delaySec = tokens[11];
    row.field[2].graphic = tokens[12];

    row.field[3].x = tokens[13];
    row.field[3].y = tokens[14];
    row.field[3].mag = tokens[15];
    row.field[3].clearScreen = tokens[16];
    row.field[3].delaySec = tokens[17];
    row.field[3].graphic = tokens[18];

    row.field[4].x = tokens[19];
    row.field[4].y = tokens[20];
    row.field[4].mag = tokens[21];
    row.field[4].delaySec = tokens[22];
    row.field[4].graphic = tokens[23];
    row.field[4].clearScreen = "N";

    row.field[1].text = tokens[24];
    row.field[2].text = tokens[25];
    row.field[3].text = tokens[26];
    row.field[4].text = tokens[27];

    return true;
} // bool parseDisplayRow(const String& rowText, DisplayRow& row)

//=====================================================
// GRAPHIC VALIDATION
//=====================================================

bool graphicIsValid(const String& g){
    if (g == "0")
        return false;

    if (g.length() < 3)
        return false;

    char t = g.charAt(0);

    if (t != 'L' && t != 'S' && t != 'C'){
        return false;
    }

    if (g.indexOf('/') < 0)
        return false;

    return true;
} //bool graphicIsValid


//=====================================================
// DRAW GRAPHIC
//=====================================================

void drawGraphic(const String& graphic){
    if (graphic.length() < 2)
        return;

    char type = graphic.charAt(0);

    //--------------------------------------------------
    // LINE
    // L/30/40/60
    // y/x1/x2
    //--------------------------------------------------

    if (type == 'L'){
        int p1 = graphic.indexOf('/');
        int p2 = graphic.indexOf('/', p1 + 1);
        int p3 = graphic.indexOf('/', p2 + 1);

        if (p1 < 0 || p2 < 0)
            return;

        if (p3 < 0)
            p3 = graphic.length();

        int y = graphic.substring(p1 + 1, p2).toInt();

        int x1 = graphic.substring(p2 + 1, p3).toInt();

        int x2 = graphic.substring(p3 + 1).toInt();

        oled.fastLineH(y, x1, x2);
        
        return;
    } //if (type == 'L')

    //--------------------------------------------------
    // RECTANGLE
    // S/5/35/35/60/N
    //--------------------------------------------------

    if (type == 'S'){
        String part[6];

        int idx = 0;
        int start = 2;

        while (idx < 5){
            int slash = graphic.indexOf('/', start);

            if (slash < 0){
                part[idx++] = graphic.substring(start);
                break;
            }

            part[idx++] = graphic.substring(start, slash);
            start = slash + 1;
        }

        if (idx < 5)
            return;

        int x0 = part[0].toInt();
        int y0 = part[1].toInt();
        int x1 = part[2].toInt();
        int y1 = part[3].toInt();

        String mode = part[4];

        if (mode == "N"){
            oled.rect(x0, y0, x1, y1, OLED_STROKE);
        }else if (mode == "F" || mode == "Y"){
            oled.rect(x0, y0, x1, y1, OLED_FILL);
        }else if (mode == "C"){
            oled.rect(x0, y0, x1, y1, OLED_CLEAR);
        }

        return;
    }

    //--------------------------------------------------
    // CIRCLE
    // C/64/32/15/F
    // x/y/radius/mode
    //--------------------------------------------------

    if (type == 'C'){
        String part[5];

        int idx = 0;
        int start = 2;

        while (idx < 4){
            int slash = graphic.indexOf('/', start);

            if (slash < 0)
            {
                part[idx++] = graphic.substring(start);
                break;
            }

            part[idx++] = graphic.substring(start, slash);

            start = slash + 1;
        }

        if (idx < 4)
            return;

        int x = part[0].toInt();
        int y = part[1].toInt();
        int r = part[2].toInt();

        String mode = part[3];

        if (mode == "L" || mode == "N" || mode == "")
        {
            oled.circle(x, y, r, OLED_STROKE);            
        }else if (mode == "F" || mode == "Y"){
            oled.circle(x, y, r, OLED_FILL);
            
        }else if (mode == "C"){
            oled.circle(x, y, r, OLED_CLEAR);
        }
    }
} //void drawGraphic

//=====================================================
// LOAD ROW BY NUMBER
//=====================================================

bool loadDisplayRow(int rowNumber, DisplayRow& row){
    File file = LittleFS.open("/text6.txt", "r");

    if (!file)
        return false;

    // Skip header row
    file.readStringUntil('\n');

    int currentRow = 1;

    while (file.available()){
        String line =
            file.readStringUntil('\n');

        line.replace("\r", "");

        if (line.length() == 0)
            continue;

        if (currentRow == rowNumber){
            file.close();
            return parseDisplayRow(line, row);
        }

        currentRow++;
    }

    file.close();
    return false;
}

//=====================================================
// BUILD ROW STRING
//=====================================================

String buildRowString(
    String xpos[],
    String ypos[],
    String magnification[],
    String clear_screen[],
    String delay1[],
    String graphic[],
    String text[],
    String Nbr_of_words,
    String placeHolder)
{
    String row;

    row += xpos[1] + TB +
           ypos[1] + TB +
           magnification[1] + TB +
           clear_screen[1] + TB +
           Nbr_of_words + TB +
           delay1[1] + TB +
           graphic[1] + TB;

    row += xpos[2] + TB +
           ypos[2] + TB +
           magnification[2] + TB +
           clear_screen[2] + TB +
           delay1[2] + TB +
           graphic[2] + TB;

    row += xpos[3] + TB +
           ypos[3] + TB +
           magnification[3] + TB +
           clear_screen[3] + TB +
           delay1[3] + TB +
           graphic[3] + TB;

    row += xpos[4] + TB +
           ypos[4] + TB +
           magnification[4] + TB +
           delay1[4] + TB +
           graphic[4] + TB;

    row += text[1] + TB +
           text[2] + TB +
           text[3] + TB +
           text[4] + TB +
           "0";

    return row;
}

//=====================================================
// SHOW TEXT
//=====================================================

void showText(int randNumber){
    DisplayRow row;

    int rowToShow = randNumber - 5;

    if (!loadDisplayRow(rowToShow, row)){
        Serial.println("Row load failed");
        return;
    }

    oled.clear();

  for (int z = 1; z <= row.words; z++){
    oled.setScale(row.field[z].mag.toInt());

    oled.setCursorXY(row.field[z].x.toInt(), row.field[z].y.toInt());

    oled.print(row.field[z].text);

    if (graphicIsValid(row.field[z].graphic)){
        drawGraphic(row.field[z].graphic);
    }

    oled.update();

    delay(row.field[z].delaySec.toInt() * 1000);

    if (row.field[z].clearScreen == "Y"){
        oled.clear();
        oled.update();
    }
  } //for (int z = 1; z <= row.words; z++)
  
} //void showText(int number)

//=====================================================
// SHOW PICTURE
//=====================================================

void showPicture(int number){
    String filename = "/pic" + String(number) + ".txt";

    uint8_t bitmap[1024];

    if (!loadBitmapFile(filename, bitmap))
        return;

    oled.clear();

    oled.drawBitmap(0, 0, bitmap, 128, 64, BITMAP_NORMAL, BUF_REPLACE);

    oled.update();
}

//--------------------------------
//- Sets myPictureFile file name -
//--------------------------------
void pic_File_Name(){
  
  myPictureFile = "/pic0.txt";
  if(randNumber == 1){
    myPictureFile = "/pic1.txt";
  }

  if(randNumber == 2){
    myPictureFile = "/pic2.txt";
  }

  if(randNumber == 3){
    myPictureFile = "/pic3.txt";
  }
  if(randNumber == 4){
    myPictureFile = "/pic4.txt";
  }

  if(randNumber == 5){
    myPictureFile = "/pic5.txt";
  }
  LoadFileName = myPictureFile;
} //void pic_File_Name()

//=====================================================
// DELETE ROW from TEXT LIST
//=====================================================
void Delete_Row(){

    int selectedRow = server.arg("row_num").toInt();

    Serial.printf("Delete Row = %d\n", selectedRow);

    File file = LittleFS.open("/text6.txt", "r");

    if (!file){
        server.send(500, "text/plain", "Unable to open text6.txt");
        return;
    }

    String output;

    // Preserve header
    String header = file.readStringUntil('\n');
    header.replace("\r", "");

    output = header + "\n";

    int currentRow = 1;

    while (file.available()) {

        String line = file.readStringUntil('\n');
        line.replace("\r", "");

        if (line.length() == 0)
            continue;

        if (currentRow == selectedRow) {

            String text[5] = {"","","","",""};
            String xpos[5] = {"0","0","0","0","0"};
            String ypos[5] = {"0","0","0","0","0"};
            String magnification[5] = {"1","1","1","1","1"};
            String delay1[5] = {"0","0","0","0","0"};
            String graphic[5] = {"0","0","0","0","0"};
            String clear_screen[5] = {"Y","Y","Y","Y","Y"};
            String Nbr_of_words = "1";

            output += buildRowString(
                xpos,
                ypos,
                magnification,
                clear_screen,
                delay1,
                graphic,
                text,
                Nbr_of_words,
                "0"
            );

        }else{

            output += line;
        }

        output += "\n";

        currentRow++;
    }

    file.close();

    file = LittleFS.open("/text6.txt", "w");

    if (!file) {
        server.send(500, "text/plain", "Unable to save text6.txt");
        return;
    }

    file.print(output);
    file.close();

    Serial.println("Row deleted");

    server.sendHeader("Location", "/");
    server.send(302, "text/plain", "");
} //void Delete_Row()

//=====================================================
// CHECKBOX SAVE
//=====================================================
void Checkbox_Save(){
   
  Setup_What_To_Display = server.arg("Display");

   if (Setup_What_To_Display == "WiFi"){
    server.sendHeader("Location", "/WiFiSetup");
    server.send(302, "text/plain", "");
    return;
   }

   if(Setup_What_To_Display == "Both"){
    Rand_Min = 0;
    Rand_Max = number_of_text_rows + 5;
   }else if(Setup_What_To_Display == "Pic"){
    Rand_Min = 0;
    Rand_Max = 5;
   }else if(Setup_What_To_Display == "Text"){
    Rand_Min = 6;
    Rand_Max = number_of_text_rows + 5;
   }
  Display_Left_Text;
  String tem1 = String(number_of_text_rows);
  File_Data_String = "DisplayMode\tTextRows\tDisplayLeftText\r\n";

  File_Data_String +=
    Setup_What_To_Display +
    "\t" +
    tem1 +
    "\t" +
    "0" +
    "\t" +
    Display_Left_Text +
    "\r\n";
  
  LoadFileName = "/Setup.txt";
  myFile = LittleFS.open(LoadFileName, "w");
  myFile.print(File_Data_String);
  myFile.close();

  Text_List();
} //void Checkbox_Save()

//=====================================================
// REPLACE ONE ROW IN TEXT FILE
//=====================================================

bool replaceRow(int rowNumber, const String& newRow){
    File file = LittleFS.open("/text6.txt", "r");

    if (!file)
        return false;

    //--------------------------------------------------
    // Preserve header row
    //--------------------------------------------------

    String header = file.readStringUntil('\n');

    header.replace("\r", "");

    String output = header + "\n";

    int currentRow = 1;

    while (file.available()){
        String line = file.readStringUntil('\n');

        line.replace("\r", "");

        if (line.length() == 0)
            continue;

        if (currentRow == rowNumber){
            output += newRow;
        }else{
            output += line;
        }

        output += "\n";

        currentRow++;
    }

    file.close();

    file = LittleFS.open("/text6.txt", "w");

    if (!file)
        return false;

    file.print(output);

    file.close();

    return true;
} // bool replaceRow(int rowNumber, const String& newRow)

//=====================================================
// RANDOM DISPLAY
//=====================================================

void displayRandom(){

    if (Rand_Min >= Rand_Max){
        int r = Rand_Min;

        prevRandomNumber = r;

        if (r <= 5)
            showPicture(r);
        else
            showText(r);

        return;
    }

    int r;

    do{
        r = random(Rand_Min, Rand_Max + 1);
    }
    while (r == prevRandomNumber);

    prevRandomNumber = r;

    if (r <= 5){
        showPicture(r);
    }else{
        showText(r);
    }
} //void displayRandom()


//=====================================================
// OTA PROGRESS BAR
//=====================================================

void showOTAProgress(const String& title, int percent){
    percent = constrain(percent, 0, 100);

    oled.clear();

    oled.setScale(1);

    oled.setCursorXY(CenterTextX(title, 1), 8);
    oled.print(title);

    String pct =
        String(percent) + "%";

    oled.setCursorXY(CenterTextX(pct, 1), 22);
    oled.print(pct);

    // Progress Bar Border

    oled.rect(
        4,   // x0
        40,  // y0
        123, // x1
        54,  // y1
        OLED_STROKE
    );

    // Filled Portion

    int fillWidth = (percent * 118) / 100;

    if (fillWidth > 0)    {
        oled.rect(
            5,
            41,
            5 + fillWidth,
            53,
            OLED_FILL
        );
    }

    oled.update();

    yield();
}

//=====================================================
// CENTER TEXT ON OLED
// Usage: oled.setCursorXY(CenterTextX(msg, 1), 20);
//=====================================================
int CenterTextX(const String& text, uint8_t fontScale, uint16_t oledWidth){

    int textWidth = text.length() * FONT_WIDTH * fontScale;

    int x = (oledWidth - textWidth) / 2;

    return (x < 0) ? 0 : x;
}

//=====================================================
// SETUP
//=====================================================

void setup(){
    Serial.begin(115200);

    pinMode(AP_MODE_PIN, INPUT_PULLUP);

    delay(100);

    otaStage = loadOTAStage();

    Serial.printf("OTA Stage = %u\n", otaStage);
    
    //------------------------------------------
    // Check AP Mode Button
    //------------------------------------------

    AP_Mode =(digitalRead(AP_MODE_PIN) == LOW) || (otaStage != OTA_NONE);

    Serial.print("AP Mode = ");

    if (AP_Mode){
        Serial.println("YES");
    }else{
        Serial.println("NO");
    }

    //------------------------------------------
    // I2C OLED
    //------------------------------------------

    oled.init(SDA_PIN, SCL_PIN);

    oled.clear();
    oled.update();

    //------------------------------------------
    // LittleFS
    //------------------------------------------

    if (!LittleFS.begin()){
        Serial.println("LittleFS Mount Failed");

        oled.setCursorXY(0, 0);
        oled.print("LittleFS Error");
        oled.update();

        while (true){
            delay(1000);
        }
    }
    
    //------------------------------------------
    // Load Setup.txt
    //------------------------------------------

    LoadFileName = "/Setup.txt";

    File myFile = LittleFS.open(LoadFileName, "r");

    if (!myFile){
        Serial.println("Setup.txt missing");

        oled.clear();

        oled.setCursorXY(0, 0);
        oled.print("Setup Missing");

        oled.update();

        while (true)
        {
            delay(1000);
        }
    }

    String header = myFile.readStringUntil('\n');

    File_Data_String = myFile.readStringUntil('\n');

    myFile.close();

    //------------------------------------------
    // Parse Setup.txt
    //------------------------------------------

    int x = File_Data_String.indexOf('\t');

    int y = File_Data_String.indexOf('\t', x + 1);

    int Last_Tab = File_Data_String.indexOf('\t', y + 1);

    if (x < 0 || y < 0 || Last_Tab < 0){
        Serial.println("Setup.txt format error");

        while (true){
            delay(1000);
        }
    }

    Setup_What_To_Display = File_Data_String.substring(0, x);

    String number_of_rows = File_Data_String.substring(x + 1, y);

    Display_Left_Text = File_Data_String.substring(Last_Tab + 1);

    Setup_What_To_Display.trim();
    number_of_rows.trim();
    Display_Left_Text.trim();

    //------------------------------------------
    // Update GLOBAL row count
    //------------------------------------------

    number_of_text_rows = number_of_rows.toInt();

    //------------------------------------------
    // Set Random Limits
    //------------------------------------------

    if (Setup_What_To_Display == "Both"){
        Rand_Min = 0;
        Rand_Max =
            number_of_text_rows + 5;
    }else if (Setup_What_To_Display == "Pic"){
        Rand_Min = 0;
        Rand_Max = 5;
    }else if (Setup_What_To_Display == "Text"){
        Rand_Min = 6;
        Rand_Max =
            number_of_text_rows + 5;
    }else{
        Rand_Min = 0;
        Rand_Max = number_of_text_rows + 5;
    }

    Serial.println();
    Serial.println("Setup Loaded");

    Serial.print("Display Mode: ");
    Serial.println(Setup_What_To_Display);

    Serial.print("Text Rows: ");
    Serial.println(number_of_text_rows);

    //------------------------------------------
    // OTA Maintenance Mode
    //------------------------------------------

    if (AP_Mode){
        switch (otaStage){
            //--------------------------------------------------
            // Reboot after Firmware OTA
            // Continue with Filesystem OTA
            //--------------------------------------------------

            case OTA_FW_INSTALLING:{
              Serial.println();
              Serial.println("======================");
              Serial.println("FIRMWARE UPDATE COMPLETE");
              Serial.println("======================");

              oled.clear();

              oled.setScale(1);

              oled.setCursorXY(CenterTextX("Firmware", 1), 18);
              oled.print("Firmware");

              oled.setCursorXY(CenterTextX("Complete", 1), 38);
              oled.print("Complete");

              oled.update();

              delay(2000);

              saveOTAStage(OTA_NONE);

              WiFi.mode(WIFI_AP_STA);

              startAP();

              return;

            } // OTA_FW_INSTALLING

            //--------------------------------------------------
            // Reboot after Filesystem OTA
            //--------------------------------------------------

            case OTA_FS_INSTALLING:{

              Serial.println();
              Serial.println("======================");
              Serial.println("FILESYSTEM UPDATE COMPLETE");
              Serial.println("======================");

              oled.clear();
              oled.setScale(1);

              oled.setCursorXY(CenterTextX("Data Files", 1), 18);
              oled.print("Data Files");

              oled.setCursorXY(CenterTextX("Complete", 1), 38);
              oled.print("Complete");

              oled.update();

              delay(2000);

              saveOTAStage(OTA_NONE);

              WiFi.mode(WIFI_AP_STA);

              startAP();

              return;
          }  //case OTA_FS_INSTALLING:

          case OTA_FW_PENDING:{
            Serial.println();
            Serial.println("======================");
            Serial.println("INSTALLING PENDING FW");
            Serial.println("======================");

            WiFi.mode(WIFI_AP_STA);

            connectToSavedWiFi();

            if (WiFi.status() != WL_CONNECTED){
                Serial.println("WiFi Connect Failed");

                saveOTAStage(OTA_NONE);

                startAP();
                return;
            }

            OTAInfo ota;

            if (!getOTAInfo(ota)){
                Serial.println("Unable to obtain OTA information");

                saveOTAStage(OTA_NONE);

                startAP();
                return;
            }

            saveOTAStage(OTA_FW_INSTALLING);

            checkForFirmwareUpdate(ota);

            return;
          } //case OTA_FW_PENDING

            //--------------------------------------------------
            // Final reboot
            //--------------------------------------------------

            case OTA_COMPLETE:{
                Serial.println();
                Serial.println("======================");
                Serial.println("OTA COMPLETE");
                Serial.println("======================");

                saveOTAStage(OTA_NONE);

                WiFi.mode(WIFI_AP_STA);

                startAP();

                return;
            }
        } //switch (otaStage)

        //--------------------------------------------------
        // Manual AP Button
        //--------------------------------------------------

        ota.showReleaseButtonScreen();

        while (digitalRead(AP_MODE_PIN) == LOW)
        {
            delay(25);
            yield();
        }

        delay(250);

        WiFi.mode(WIFI_AP_STA);

        startAP();

        return;
    } // if (AP_Mode)

    //------------------------------------------
    // Normal Display Mode
    //------------------------------------------

    // Make absolutely certain WiFi is OFF
    WiFi.persistent(false);
    WiFi.setAutoReconnect(false);
    WiFi.disconnect(true);
    WiFi.mode(WIFI_OFF);
    WiFi.forceSleepBegin();

    delay(1);

    Serial.println();
    Serial.println("======================");
    Serial.println("NORMAL DISPLAY MODE");
    Serial.println("======================");
    Serial.println("WiFi Disabled");

    randomSeed(micros());

    showSplashScreen();

    displayRandom();

    lastChange = millis();
 } //void Setup

//=====================================================
// LOOP
//=====================================================

void loop(){
    //------------------------------------------
    // OTA/AP Mode
    //------------------------------------------

    if (AP_Mode){
        ota.handle();
        return;
    }

    //------------------------------------------
    // Normal Display Mode
    //------------------------------------------

    if (millis() - lastChange >= DISPLAY_TIME){
        lastChange = millis();
        displayRandom();
    }
} //Loop
