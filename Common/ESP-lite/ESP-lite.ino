#include <ESP8266WiFi.h>        // Library for Wi-Fi functionality
#include <ESP8266WebServer.h>   // Library to create and manage a web server
#include <FS.h>                 // Library for working with file systems (SPIFFS)

const char* ssid = "Titenet-IoT";         // Wi-Fi network name (SSID)
const char* password = "7kDtaphg";  // Wi-Fi network password


ESP8266WebServer server(80);    // Create an instance of the WebServer on port 80 (default HTTP port)


void setup() {
  Serial.begin(9600); 

  
  // Initialize the file system (SPIFFS) on the ESP8266
  if (!SPIFFS.begin()) {        // Initialize and check success on SPIFFS
    Serial.println("Error while mounting SPIFFS"); 
    return; 
  }

  // Connect to the Wi-Fi network using the provided SSID and password
  Serial.print("\nConnecting to " + (String)ssid);
  WiFi.mode(WIFI_STA);
  WiFi.begin(ssid, password);
  unsigned long startTime = millis();
  while (WiFi.status() != WL_CONNECTED && millis() - startTime < 30000) {
    delay(1000);
    Serial.print("Wi-Fi status: ");
    Serial.println(WiFi.status());
  }
  if (WiFi.status() != WL_CONNECTED) {
    Serial.println("Connection timed out. Reset the ESP to try again.");
    return;
  }
  Serial.println("IP address: " + WiFi.localIP().toString());


  // Set up the web pages (URLS) and files that the server will show/use when someone visits the site
  server.serveStatic("/", SPIFFS, "/index.html");             // Serves and shows the main webpage (HTML file) when someone visits the home page
  server.serveStatic("/style.css", SPIFFS, "/style.css");     // Serve the CSS file for styling
  server.serveStatic("/script.js", SPIFFS, "/script.js");     // Serve the JavaScript file
  server.serveStatic("/favicon.ico", SPIFFS, "/favicon.png"); // Serve a favicon (small icon) for the website


  // Define custom actions/function calls for specific URLs (ie when a button press from webpage requests a particular URL)
  server.on("/forwards10", [](){ handleMove(10); });      // When requesting URL "/forwards5", call the handleMove function with parameter 5
  server.on("/forwards50", [](){ handleMove(50); });    // [](){ handleMove(x); } is a lambda function that contains the code  
  server.on("/backwards10", [](){ handleMove(-10); });    // to be executed when the route is visited. These lambda functions call
  server.on("/backwards50", [](){ handleMove(-50); });  // handleMove(x) as soon as it's triggered.
  server.on("/compass", handleCompass);                 // When requesting URL "/compass", call the handleCompass function
  
  server.on("/speed", handleSpeed);
  server.on("/find-north", []() { handleHeading(0); });
  server.on("/find-east",  []() { handleHeading(90); });
  server.on("/find-south", []() { handleHeading(180); });
  server.on("/find-west",  []() { handleHeading(270); });
  server.on("/calibrate-north", HTTP_POST, []() {
    Serial.println("Calibrate:North");
    server.send(204);
  });


  //  If someone tries to access a URL that does not exist (e.g. due to a typo), call the handleNotFound function
  server.onNotFound(handleNotFound);


  // Start the web server
  server.begin();
}


void loop() {
  server.handleClient();  // Listen for incoming HTTP requests and respond to them
}


// This function is called when a non-existing URL is accessed (404 error)
void handleNotFound() {
  server.send(404, "text/plain", "404: Not Found"); // Send a 404 response with a plain text message
}


// This function handles movement commands like "/forwards5" or "/backwards20"
void handleMove(int distance) {
  Serial.println("Move:" + String(distance));       // Print the movement distance to the serial monitor for Arduino Mega
  server.send(200);                                 // Send a 200 OK response to the client (browser)
}

void handleSpeed() {
  String value = server.arg("value");
  int percent = value.toInt();

  if (percent < 1 || percent > 100 || value != String(percent)) {
    server.send(400, "text/plain", "Enter a whole number from 1 to 100.");
    return;
  }

  Serial.print("Speed:");
  Serial.println(percent);
  server.send(200, "text/plain", "Speed set.");
}

void handleHeading(int degrees) {
  Serial.print("degree:");
  Serial.println(degrees);
  server.send(200);
}


// This function handles the compass command (like "/compass?value=30")
void handleCompass() {
  if (server.hasArg("value")) {                     // Check if there is a "value" argument in the request URL
    String valueString = server.arg("value");       // Get the "value" argument from the URL
    Serial.println("Turn:" + valueString);          // Print the compass value to the serial monitor
  }
  server.send(200);
}
