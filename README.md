# Selfy-Water
A self watering plant based on a Tiny Model.
# Credits: 
taifunwifi -> https://puravidaapps.com/wifi.php <br>
ursai2tcpserver -> https://ullisroboterseite.de/android-AI2-TCPServer-en.html <br>
mit inventor  -> https://ai2a.appinventor.mit.edu <br>

# How to use
## 1.Connecting the PICO to our WIFI
1. After installing the apk, **connect to the Selfy-Water WIFI** <br>
2. While connected go to the main panel and use the item selector and **select your desired network** <br>
3. After selecting the network type the **network's password** into the text box down below and then **press the button underneath** <br>

   Note: If everything went smoothly you'll see that the pico's connected to your network! <br>
## 2.Sending commands to our PICO
1. Down below in the main panel there's a **next button**, press it, it'll bring you right to the control panel <br>
2. In the control pannel you'll have to type down the **pico's ip address** (for more information visit the FINDING OUT THE PICO'S ADDRESS section) <br>
3. Now to check if you are truly connected press the **PING BUTTON**, you should see an **OK** in the textbox below <br>
4. Done!(Good Yob) <br>
# Media
![image](Media/App_Control_Panel_Logic.png)

![image](Media/App_Main_Panel.png)

![image](Media/App_Main_Panel_Logic.png)

![image](Media/App_Control_Panel.png)

# FINDING OUT THE PICO'S ADDRESS

There are multiple ways to find out the Pico's address, such as connecting through your gateaway to your **router's control page** <br>
 but here, there's a simpler way to find it, just connect the pico to a UART compatible device and read the input from it on a RESET. 

# DISCLAIMER
USE AT YOUR OWN RISK. THIS PROJECT MIGHT WORK OR NOT AND ITS FUNCTIONALITY DEPENDS HIGHLY ON THE ARCHITECTURE AND TOOLS USED. I AM NOT RESPONSABLE FOR ANYTHING THAT YOU DO WITH IT. Now that I'm done with the warnings, have fun and hope it helps ya :P