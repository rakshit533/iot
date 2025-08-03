#include <ESP8266WiFi.h>
#include <WiFiClientSecureBearSSL.h>
#include <PubSubClient.h>
#include <DHT.h>

// WiFi credentials
const char* ssid = "Le re land ke";
const char* password = "amnu2785";

// AWS IoT Core endpoint and MQTT topic
const char* mqtt_server = "a1ci115oh9chcj-ats.iot.eu-north-1.amazonaws.com";
const int mqtt_port = 8883;
const char* mqtt_topic = "rakshit/test";

// DHT configuration
#define DHTPIN D4       // GPIO2 (D4 on NodeMCU)
#define DHTTYPE DHT11   // Change to DHT22 if needed
DHT dht(DHTPIN, DHTTYPE);

// Certificate data (use your actual certificate content)
static const char* ca_cert = R"EOF(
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

static const char* client_cert = R"KEY(
-----BEGIN PUBLIC KEY-----
MIIBIjANBgkqhkiG9w0BAQEFAAOCAQ8AMIIBCgKCAQEAq6ikOgb9pxBeM1VpR/yG
JulAyRJA/YLexm62pPVloZOGSxd/YDPQ9+ANNlltYIiLPbFbejC5AbkUixMWPk/7
A9oMhYzyFkZM8EAa+hPGZ9rqu1Fhv3JiQaV1uQEydXbs+aCFhZFJo0n9ELK2AR7l
1uO7PrbzbYFm7TdCdAU/sDaZBUYkN0epdOiTAPT87jCBXRLLmYwDH9mPbDbkwAPa
npRNUeT5hkzHZUowI1L5ImGQkxxelrUARjNFP9GsrGtdUDfb7Nnh2poCVJp6rPvr
pIXT9QtxdB5MRT0P0my/lvATXzaN96HAoT/epu3Kj5RhcuSgQtjJpLScObwQXyNX
iQIDAQAB
-----END PUBLIC KEY-----
)KEY";

static const char* client_key = R"KEY(
-----BEGIN RSA PRIVATE KEY-----
MIIEogIBAAKCAQEAq6ikOgb9pxBeM1VpR/yGJulAyRJA/YLexm62pPVloZOGSxd/
YDPQ9+ANNlltYIiLPbFbejC5AbkUixMWPk/7A9oMhYzyFkZM8EAa+hPGZ9rqu1Fh
v3JiQaV1uQEydXbs+aCFhZFJo0n9ELK2AR7l1uO7PrbzbYFm7TdCdAU/sDaZBUYk
N0epdOiTAPT87jCBXRLLmYwDH9mPbDbkwAPanpRNUeT5hkzHZUowI1L5ImGQkxxe
lrUARjNFP9GsrGtdUDfb7Nnh2poCVJp6rPvrpIXT9QtxdB5MRT0P0my/lvATXzaN
96HAoT/epu3Kj5RhcuSgQtjJpLScObwQXyNXiQIDAQABAoIBAQCGm0yEkDzRh51G
xcA0CcossxXxVlYONVR56BFjE2dpp2RUeA2TI67G4TObHc8ONqRxcSVZkOFSf46j
bAkyPceJgq/0/cxMOT5V2v8MgPtBL0KINs3esVRpQ9UniM/HmsVDDmQFlCNZX0iJ
kon0IQV8V8HZ8N68TQ+oDoAWuJLzmuLmnthE0F/X5ggKKrl05X9Cma1IibU7TOaM
4L4YcQ7L+PQP3cOGgcTZZLlB8jigJAk9oOZbDdTPTp60+D9piSdK5gRI8abudPlR
FLDGGCs4GWWTyGJD2HPcGMEMCeAjlziJjDDjWGR2unUBlkQ97ARFjBU0WNnn8IqU
XfisAK7xAoGBAOKzfVHQQGuryda/CFXSNG4c/NViM8JWLANi+SkQuhGZkZSBJYR8
dfP+VT4F0bwZTwFd00YM2dTY0LxlAHgYbgP44MYeFlTsCoLRfDnWz5Tjw9oJVedh
XTQ0SNcMzJXjzN0KPbZOgZfdlxexIL8f/hR8Zo+tdG/8dRD77Ahkfn0NAoGBAMHY
DMOUV03sjvjUn5PCJmgQPpxYapnM+t1E6DegXjzcvfpr7MQln8Ejtbag+hwSVGRU
bHWBxTZUtvwG8+n7gXJyf1BvJVioBi51ktvnepr3lxAd9jzdeXUtF0kFu1xMdXMm
tLv8d+NOy67sstQNMqbCkwhlnrOHK1ySLh1wbD1tAoGAKSAontvpo97BOezj5TXB
/yvRDiDHhPy+9UpSKwn2x1SVnVwkYzl06HN+IUdK+hWZSIUt26pfJgbDLzofcKn1
41CV7jrtEDDV409/erqmY7tB/17sL5JxJxRJFoIi5xoxQvQlp9nsFpHDZC/k4ec6
35qFvJDZ66rfzdn1wrwAWk0Cf2k/5a5L3RtyVi7FQ9/2iuP17gj1+OuJYKzDvVJ2
wLRLJtvRvbzCsPstaHzA6wxS53+SV1F2JJ5bYP92xvlElgSOJpKFxsFcef6/1/2O
sgNya5NUsV5a4pe84+fCNPjoitz7Jybq7i19mxpfarm4cMga3bqxcnoH6oNY27Eg
WaUCgYEAzUS7nNyqIZ2nMzOdR5QKgov0+D+ReUcsLm8YBvwUyIKcUnN62k/9gGWG
K7+IYwx41FavRgy0+6nu7xd/Zo94VrvaLHARL/ogB/IwUbw2uBdMEedmtqJseVVg
eD6sASYLbgdB9h8/6qLQfSlmR/zRTiZeITWdTcKTLcrDKmjWJIU=
-----END RSA PRIVATE KEY-----
)KEY";

// Create secure client and MQTT client
BearSSL::WiFiClientSecure net;
PubSubClient client(net);

void connectAWS() {
  net.setTrustAnchors(new BearSSL::X509List(ca_cert));
  net.setClientRSACert(new BearSSL::X509List(client_cert), new BearSSL::PrivateKey(client_key));
  client.setServer(mqtt_server, mqtt_port);

  while (!client.connected()) {
    Serial.print("Connecting to AWS IoT...");
    if (client.connect("ESP8266Client")) {
      Serial.println("Connected!");
    } else {
      Serial.print("Failed. State=");
      Serial.println(client.state());
      delay(2000);
    }
  }
}

void setup() {
  Serial.begin(115200);
  dht.begin();

  WiFi.begin(ssid, password);
  Serial.print("Connecting to WiFi");
  while (WiFi.status() != WL_CONNECTED) {
    delay(1000);
    Serial.print(".");
  }
  Serial.println("\nWiFi connected.");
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
    Serial.println("Failed to read from DHT sensor!");
    return;
  }

  // Format message as JSON
  String payload = "{\"temperature\": ";
  payload += temp;
  payload += ", \"humidity\": ";
  payload += hum;
  payload += "}";

  // Print and publish
  Serial.print("Publishing: ");
  Serial.println(payload);
  client.publish(mqtt_topic, payload.c_str());

  delay(5000); // Publish every 5 seconds
}
