#include <ESP8266WiFi.h>
#include <WiFiClientSecureBearSSL.h>
#include <PubSubClient.h>
#include <DHT.h>

// WiFi credentials
const char* ssid = "Le re land ke";
const char* password = "amnu2785";

// AWS IoT endpoint and MQTT topic
const char* mqtt_server = "a1ci115oh9chcj-ats.iot.eu-north-1.amazonaws.com";
const int mqtt_port = 8883;
const char* mqtt_topic = "rakshit/test";

// DHT config
#define DHTPIN 2 // GPIO2 (NodeMCU D4)
#define DHTTYPE DHT11 // or DHT22
DHT dht(DHTPIN, DHTTYPE);

// Certificates
static const char ca_cert[] PROGMEM = R"EOF(
-----BEGIN CERTIFICATE-----
MIIDQTCCAimgAwIBAgITBmyfz5m/jAo54vB4ikPmljZbyjANBgkqhkiG9w0BAQsF
ADA5MQswCQYDVQQGEwJVUzEPMA0GA1UEChMGQW1hem9uMRkwFwYDVQQDExBBbWF6
b24gUm9vdCBDQSAxMB4XDTE1MDUyNjAwMDAwMFoXDTM4MDExNzAwMDAwMFowOTEL
MAkGA1UEBhMCVVMxDzANBgNVBAoTBkFtYXpvbjEZMBcGA1UEAxMQQW1hem9uIFJv
b3QgQ0EgMTCCASIwDQYJKoZIhvcNAQEBBQADggEPADCCAQoCggEBALJ4gHHKeNXj
ca9HgFB0fW7Y14h29Jlo91ghYPl0hAEvrAIthtOgQ3pOsqTQNroBvo3bSMgHFzZM
9O6II8c+6zf1tRn4SWiw3te5djgdYZ6k/oI2peVKVuRF4fn9tBb6dNqcmzU5L/qw
IFAGbHrQgLKm+a/sRxmPUDgH3KKHOVj4utWp+UhnMJbulHheb4mjUcAwhmahRWa6
VOujw5H5SNz/0egwLX0tdHA114gk957EWW67c4cX8jJGKLhD+rcdqsq08p8kDi1L
93FcXmn/6pUCyziKrlA4b9v7LWIbxcceVOF34GfID5yHI9Y/QCB/IIDEgEw+OyQm
jgSubJrIqg0CAwEAAaNCMEAwDwYDVR0TAQH/BAUwAwEB/zAOBgNVHQ8BAf8EBAMC
AYYwHQYDVR0OBBYEFIQYzIU07LwMlJQuCFmcx7IQTgoIMA0GCSqGSIb3DQEBCwUA
A4IBAQCY8jdaQZChGsV2USggNiMOruYou6r4lK5IpDB/G/wkjUu0yKGX9rbxenDI
U5PMCCjjmCXPI6T53iHTfIUJrU6adTrCC2qJeHZERxhlbI1Bjjt/msv0tadQ1wUs
N+gDS63pYaACbvXy8MWy7Vu33PqUXHeeE6V/Uq2V8viTO96LXFvKWlJbYK8U90vv
o/ufQJVtMVT8QtPHRh8jrdkPSHCa2XV4cdFyQzR1bldZwgJcJmApzyMZFo6IQ6XU
5MsI+yMRQ+hDKXJioaldXgjUkK642M4UwtBV8ob2xJNDd2ZhwLnoQdeXeGADbkpy
rqXRfboQnoZsG4q5WTP468SQvvG5
-----END CERTIFICATE-----
)EOF";

static const char client_cert[] PROGMEM = R"KEY(
-----BEGIN CERTIFICATE-----
MIIDWTCCAkGgAwIBAgIUVoCmup1c/zgFtreWB85txcd3lOkwDQYJKoZIhvcNAQEL
BQAwTTFLMEkGA1UECwxCQW1hem9uIFdlYiBTZXJ2aWNlcyBPPUFtYXpvbi5jb20g
SW5jLiBMPVNlYXR0bGUgU1Q9V2FzaGluZ3RvbiBDPVVTMB4XDTI1MDgwMzIyMTQ0
MVoXDTQ5MTIzMTIzNTk1OVowHjEcMBoGA1UEAwwTQVdTIElvVCBDZXJ0aWZpY2F0
ZTCCASIwDQYJKoZIhvcNAQEBBQADggEPADCCAQoCggEBAMEUsbWdNjkarsI239Nj
ttKKo23QnciEdNfD0ImJHROzmv2g1JUVue1new28YvTO/K0RuaIm6sLulSUL3ECI
7CcYQP4Bf3XfbqFFGeKIP4shn7xWu0usFHjltMImoMXQ6tZFzvWvVhRnCPBZ7pXh
NgGmaQ8Uk82CD/Hv5qnnYqDesWLu99ou06xWovNxuH7h3g7n/t/JzzUiFJ7slLfG
Zn5ZQpsWnUWFnel68f7OyX0fGX+i5IG757e6hRVVsYR40UPOw1tM1lPkj3/v0a8f
SYbqWS5OiwOKLGsba+SS2rxVzfmtWF4bNvcxDVxBtssHg6mXuMjTxQHc8pzAA1FT
5YMCAwEAAaNgMF4wHwYDVR0jBBgwFoAUEDjOzD3PtaCumNuqC0DGTNeAPu8wHQYD
VR0OBBYEFBxLeUF1w6DEbhzJAuq55ZPOxD+sMAwGA1UdEwEB/wQCMAAwDgYDVR0P
AQH/BAQDAgeAMA0GCSqGSIb3DQEBCwUAA4IBAQBoMYkdWLdHuShnYwFRXvOTr1HN
aMNVtPru5N/cL/MAcAxuNzwfvN2EVhgfQUA4mrbs1Y34Lf6yAg679wvzlC77xKRc
yibT6ofFVtmGGcIUzePLyQaTfV6mOHc8NG+hcShyTTdYAZBcg2fGtnaZxNFsI4Pq
Xe5VSmJVTLwfDPScR+sSV7oeqhlkvTLPzXncJp6af7icmcr3l9Mj8nx4L8FussGR
Dcb+RE1g+W1WwviFmKdIgFrdqkGlhRoQlajgEA1+MXmmQfhknwneeUpx4H5FseMv
JjfZ0r11x1BzivrVe/bYAMDXa0tFngzi1RIaCn7K1SR/UwYgiLaH7rb1V0in
-----END CERTIFICATE-----

)KEY";

static const char client_key[] PROGMEM = R"KEY(
-----BEGIN RSA PRIVATE KEY-----
MIIEogIBAAKCAQEAwRSxtZ02ORquwjbf02O20oqjbdCdyIR018PQiYkdE7Oa/aDU
lRW57Wd7Dbxi9M78rRG5oibqwu6VJQvcQIjsJxhA/gF/dd9uoUUZ4og/iyGfvFa7
S6wUeOW0wiagxdDq1kXO9a9WFGcI8FnuleE2AaZpDxSTzYIP8e/mqedioN6xYu73
2i7TrFai83G4fuHeDuf+38nPNSIUnuyUt8ZmfllCmxadRYWd6Xrx/s7JfR8Zf6Lk
gbvnt7qFFVWxhHjRQ87DW0zWU+SPf+/Rrx9JhupZLk6LA4osaxtr5JLavFXN+a1Y
Xhs29zENXEG2yweDqZe4yNPFAdzynMADUVPlgwIDAQABAoIBAHkf20/cfPyb0ZAC
zq0U+8betCGa4rC873O/4p21R2lpncyITXPtOkNFTHvUd5uuEfMckIC5u0JoW2Xv
J8/QVZ086OCv3d77OLKw38ktwfctM8D6A+s322vwZlH525fdNMUQ7AFSakTIUmI9
eJ/LtY6Zb4THWuVsN0aGQgTKJCRYFmcCFxtw/nDOtzeXK0b4ezy4M6gSdu/ME1To
YQA5sSE9TMQvzsyhWUt/g95aG/tn+peWeeLxVV5JfNr4TYkKdiHHwW89ULtSFjJy
rqXb33BsKTR4T3F6aQLfT8KhE05ddwMeWOpZQq+vPrxX+Cg9CbC7LNRkfJbebmBO
D1ri6UkCgYEA/IwIVXNhthyHGbijmWHlI5NJlxVLLw0h6C4v7D93hvjPLroMGjro
NZxr4XsynmEEXeautLd11el4EpI0EbC6W2IN3OFCusepEPCAEwHs/RI6Nhah+5Fi
h348rcj23eX4rfFc7ZFEFOU1hw18UNpkWHueMpevEORSchxXHBQUXr8CgYEAw7iE
gA7KtnK7F/A//ztALNq6wOGp4GIqIoJCw5PR20ziw9zHRPbgC+WqPSRY5hoRisnr
pzEGqSSM9jrYGIfFg6j9wlY0xf6f/znxsKm7LeMMC8zwALFmmYqBFqcIhsAt58he
lstB9w5nDs6Ahv8YO1oUXTqbJhTK1cp5YaBNLj0CgYA/ilf6b+pQsILJVOxMhhXp
yoAEdEYTU4GJcj16eklveyBdiE/NNa8A9hcqhx2oPY6ktYqVS2dpZ7FfMsvI+6cX
oOcOANsSNXPzIB+JKL3gunpM64rbyat5nahUrTB3ign0cbrIxvjTLQw3q4vwp9IB
dTDLV+CjJl8b+Mdt+Btb7wKBgGd2HvTi3N3dgHGDGxF87MvJRHe50uc+fS+I1Go2
tfTLjAQlrWETcBRZ78gqcqQQm71WSDA1hmPbYni3Wox9GTgkGSCmGXegxktRAiZ1
UvFK2I9UYnq7TJVV1i93VNaGuL2R+g6Um+ZRwsDdAKxcJR8a2zD9Tg6vZxnk0o19
A8+xAoGAMJk0ECO8/UIqP5y5pxByTd9Du0v1TpW8f5OceSd8kJF1MKSAOOjOfDNR
wh6RbuwGzZfRfSkw25Ahs/vhro95MpAK8SovIT1zlEwG2E3df0b+WrejX8TOcjkM
IXfqMBTQW5amnrpLXk8u/ZhyRYOeC3CqKUUP6S+LX7xYtHPTSe4=
-----END RSA PRIVATE KEY-----

)KEY";

// AWS IoT client setup
BearSSL::WiFiClientSecure net;
PubSubClient client(net);

void connectAWS() {
Serial.println("⏳ Syncing time...");
configTime(0, 0, "pool.ntp.org", "time.nist.gov");
while (time(nullptr) < 100000) {
Serial.print(".");
delay(500);
}
Serial.println(" ✅ Time synced.");

net.setTrustAnchors(new BearSSL::X509List(ca_cert));
net.setClientRSACert(new BearSSL::X509List(client_cert), new BearSSL::PrivateKey(client_key));
client.setServer(mqtt_server, mqtt_port);

while (!client.connected()) {
Serial.println("🔌 Connecting to AWS IoT...");
if (client.connect("ESP8266Client01")) {
Serial.println("✅ Connected to AWS!");
} else {
Serial.print("❌ MQTT connect failed, state=");
Serial.println(client.state());
delay(3000);
}
}
}

void setup() {
Serial.begin(115200);
delay(100);
dht.begin();

Serial.print("📡 Connecting to WiFi...");
WiFi.begin(ssid, password);
while (WiFi.status() != WL_CONNECTED) {
delay(1000);
Serial.print(".");
}
Serial.println(" Connected!");

connectAWS();
}
void loop() {
if (!client.connected()) {
connectAWS();
}

client.loop();

float temp = dht.readTemperature();
float hum = dht.readHumidity();

if (isnan(temp) || isnan(hum)) {
Serial.println("⚠️ Failed to read from DHT sensor!");
return;
}

// Prepare JSON payload
char payload[128];
snprintf(payload, sizeof(payload), "{\"temperature\": %.2f, \"humidity\": %.2f}", temp, hum);

// Publish to MQTT
Serial.print("📤 Publishing: ");
Serial.println(payload);
client.publish(mqtt_topic, payload);

delay(10000); // wait 10 seconds
}