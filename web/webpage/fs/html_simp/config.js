var config = {
    "isShowIAX2":0,
    "isShowWifi":0,
    "isShowLAN":0,
    "isShowVPN":1,
    "isShowSotfKey":0,
    "supportBlackList":1,
    "isShowContact":0,
    "isShowCloudPBook":0,
    "isShowFilter":1,
    "memoryKeyValue":0,
    "isShowActionPlan":0,
    "isShowRecord":1,
    "isShowDoorPhone":1,
    "isShowIpv6_conf":1,
    "isShowScreenRecord":0,
    "dsskeyIconsShow":0,
    "fileSizeMax_Ring":1024*500,
    "fileSizeMax_Cert":1024*10,
    "fileSizeMax_Icon":1024*10,
    "fileSizeMax_Pbook":1024*1024,
    "fileSizeMax_Bmp":1024*1024,
    "enableRecord":"none",
    "inforHardware":"",
    "sysNetwork":"",
    "clearTable":"",
    "clearEtc":"none",
    "ringUpgrade":"",
    "backPictureUpgrade":"none",
    "dsskeyIconsSetting":"none",
    "DnsDomain":"",
    "handsetVolume":"none",
    "SpeakerphoneVolume":"",
    "HeadsetVolume":"none",
    "TimeSynchronizedviaDHCP":"",
    "TimeSynchronizedviaDHCPv6":"",
    "DateFormat":"",
    "DaylightSavingTimeSettings":"",
    "ScreenConfiguration":"",
    "LCDMenuPasswordSettings":"",
    "keyboardSettings":"",
    "ManageCloudPhonebooks":"",
    "LDAPSettings":"",
    "bw_ldap":"",
    "callLog":"none",
    "deviceLog":"",
    "SecuritySettings":"",
    "RingType":"",
    "application":"none",
    "contacts":"",
    "appBr":"",
    "EnableTelnet":"none",
    "TelnetPort":"none",
    "PPTP":"none",
    "PPTPTitle":"none",
    "PPTPBody":"none",
    "CallerDisplayType":"none",
    "RedialSetting":"none",
    "PowerLED":"none",
    "LineLED":"none",
    "BLF_LED":"",    
    "TIM_DateFormat_RW":[],
    "contrast":"",
    "PINtoLock":"",
    "FUN_Key_SubType_MKSelector":[0,1,2,3,4,5,6,9,10],
    "FUN_Key_Type_Selector":[2,5,6,7,9,11],
    "selectCustomSoftKey": [2, 11, 12],
    "POWER_LIGHT":"",
    "ProgrammableTitle":"",
    "ProgrammableBody":"",
    "dspEhsType":"none",
    "IlbcPayloadType":"",
    "G_723_1_BitRate":"none",
    "disableMuteforRing": "",
    "HciCapture":"none",
    "isShowDtmfCode":"none",
    "httpPort": [80, 65535],
    "httpsPort": [80, 65535],
    "isShowFunKey":0,
    "isShowDialPlan":0,
    "isSupportLcd":"none",
    "isSupportMirrorAndRotate":"none",
    "isSupportWideDynamic":"none",
    "isSupportIRCut":"none",
    "isSupportIRCutSwap":"none",
    "isSupportImageSwitch":"none",
    "isSupportSoftKey":"none",
    "isSupportHandset":"none",
    "dndSettings":"none",
    "vqSettings":"none",
    "callHoldSettings":"none",
    "smsSettings":"none",
    "RestrictIncomSettings":"none",
    "sipHotspotSelector":[0],
    "isShowFdmsInfo":1,
    "isUpgradeByBase":1,
    "displayMosaicFrames":"none",
    "whiteListShow":"none",
    "recordToneSetting":"none",
    "isCameraDevice":1,
    "enableTamperAlarm":"none",
    "enableLinein":"none",
    "enableLineout":"none",
    "isSupportH265Url":"",
    "isSupportLineout":0,
    "isSupportH265":0,
    "isSupportFillLight":"none",
    "HandsetMicGain":""
};

function getConfig() {
    //var displayTokenList = document.querySelectorAll("[displaytoken='product']");
    var displayTokenArr = new Array();
    var elemArr = ["form", "div", "tr", "td", "li"];
    for(var j=0; j<elemArr.length; j++){
        var elems = document.getElementsByTagName(elemArr[j]);
        for(var i=0; i<elems.length; i++){
            if(elems[i].getAttribute("displaytoken") == "product"){
                displayTokenArr[displayTokenArr.length] = elems[i];
            }
        }
    }

    for (var i = 0; i < displayTokenArr.length; i++) {
        var displayTokenID = displayTokenArr[i].id;
        displayTokenArr[i].style.display = config[displayTokenID];
    }

    //var optionRm = document.querySelectorAll("[optionrm = 'true']");
    var optionRm = new Array();
    var selects = document.getElementsByTagName("select");
    for(var i=0; i<selects.length; i++){
        if(selects[i].getAttribute("optionrm") == "true"){
            optionRm[optionRm.length] = selects[i];
        }
    }

    for (var i = 0; i < optionRm.length; i++) {
        var selectID = optionRm[i].id;
        var configname = selectID.split("(")[0];
        var selectElement = document.getElementById(selectID);
        var optionNum = config[configname];

        for (var j = 0; j < optionNum.length; j++) {
            if (j == 0) {
                selectElement.options.remove(optionNum[j]);
            } else {
                selectElement.options.remove(optionNum[j] - j);
            }
        }
    }

    var forms = document.getElementsByTagName("form");
    for(var i=0; i<forms.length; i++){
        //var sizeControlElement = forms[i].querySelectorAll("[sizeControl = 'true']");
        var inputs = forms[i].getElementsByTagName("input");
        var sizeControlElement = new Array();
        var submitBtn;
        for(var n=0; n<inputs.length; n++){
            if(inputs[n].getAttribute("sizeControl") == "true"){
                sizeControlElement[sizeControlElement.length] = inputs[n];
            }
            if(inputs[n].getAttribute("type") == "submit"){
                submitBtn = inputs[n];
            }
        }
        if(sizeControlElement.length > 0 ){
            for(var j=0; j<sizeControlElement.length; j++){
                var span = document.createElement("span");
                var elId = sizeControlElement[j].id;
                var startSize = config[elId][0];
                var endSize = config[elId][1];
                if (parseInt(startSize) >= 1024)
                {
                    span.innerHTML = "(" + startSize + "~" + endSize + ")";
                }
                insertAfter(span, sizeControlElement[j]);
                sizeControlElement[j].oninput = function(){
                    var isRight = true;
                    var errorBox = new Array();
                    var rightBox = new Array();
                    for(var n = 0; n<sizeControlElement.length; n++){
                        var val = sizeControlElement[n].value;
                        var elemid = sizeControlElement[n].id;
                        var start = config[elemid][0];
                        var end = config[elemid][1];
                        if(parseInt(val) < parseInt(start) || parseInt(val) > parseInt(end)){
                            isRight = false;
                            errorBox[errorBox.length] = sizeControlElement[n]
                        }else{
                            rightBox[rightBox.length] = sizeControlElement[n];
                        }
                    }

                    if(isRight){
                        submitBtn.disabled = false;
                        for(var m=0; m<sizeControlElement.length; m++){
                            sizeControlElement[m].style.border = "1px solid #7F9DB9";
                        }
                    }else{
                        submitBtn.disabled = true;
                        for(var m=0; m<errorBox.length; m++){
                            errorBox[m].style.border = "1px solid #aa0000";
                        }
                        for(var m=0; m<rightBox.length; m++){
                            rightBox[m].style.border = "1px solid #7F9DB9";
                        }
                    }
                }
            }
        }
    }
}

function insertAfter( newElement, targetElement ){
    var parent = targetElement.parentNode;
    if( parent.lastChild == targetElement ){
        parent.appendChild( newElement, targetElement );
    }else{
        parent.insertBefore( newElement, targetElement.nextSibling );
    };
};
