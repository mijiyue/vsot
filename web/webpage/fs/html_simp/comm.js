var	names = new Array();
var names_href = new Array();
var userLv = 10;
var ENCODE_BASE64_PREFIX = "$EP^%39]";

var baseUpgradeFlag = 0;

function softwareUpdateByBaseFlagSet(flag)
{
    baseUpgradeFlag = flag;
}

function softwareUpdateByBaseFlagGet()
{
    return baseUpgradeFlag;
}

function createPhoneTitleCell(names, names_href) {
	var tab = document.getElementById("navUl");
	
	for (var i=0; i<names.length; i++) {
		var insertLi = document.createElement("li");
		
		insertLi.innerHTML = '<a href="'+names_href[i]+'"  class=""  onclick="changeICON()">'+names[i]+'</a>';
		tab.appendChild(insertLi);
		
	}
}

function changeCSS() {
	if ((navigator.userAgent.match(/(phone|pad|pod|iPhone|iPod|ios|iPad|Android|Mobile|BlackBerry|IEMobile|MQQBrowser|JUC|Fennec|wOSBrowser|BrowserNG|WebOS|Symbian|Windows Phone)/i))) {
		var cssHref = document.getElementById("cssLink");
		cssHref.setAttribute("href","main.css");
	}
}

changeCSS();

function changeICON(a,href){
	top.window.frames["title"].changeicon(); //修改列表框的样式
	
	//涟漪效果实现
	var ripple = document.createElement('div'),speed = 8;
	var offsetX = event.offsetX;
	var offsetY = event.offsetY,
		radiusX = (a.offsetWidth - offsetX > offsetX? a.offsetWidth - offsetX:offsetX),
        radiusY = (a.offsetHeight - offsetY > offsetY? a.offsetHeight - offsetY:offsetY),
        offsetSize = Math.sqrt(Math.pow(radiusX,2) + Math.pow(radiusY,2));

	a.appendChild(ripple);
	
	var interval = setInterval(function () {
      ripple.style.width = (ripple.offsetWidth + speed) + 'px';
      ripple.style.height = (ripple.offsetWidth + speed) + 'px';
      ripple.style.left = (offsetX - ripple.offsetWidth/2) + 'px';
      ripple.style.top = (offsetY - ripple.offsetHeight/2) + 'px';
      ripple.style.opacity = ripple.offsetWidth/offsetSize/2;
	  a.style.boxShadow = "0px 1px 2px 1px #ba120a inset";
	  a.style.border = "1px solid #dd191d";
      if(ripple.offsetWidth >= offsetSize*2 && ripple.offsetHeight >= offsetSize*2) {
		a.removeChild(ripple);
        clearInterval(interval);
		window.location.href = href;
      }
    }, 5);
}

function changed(){
	var nav = document.getElementById("nav");
	var st = document.body.scrollTop;
	var sl = document.body.scrollLeft;
	var nh = nav.style.height;

	nav.style.top = st + 10 +"px";
	nav.style.left = sl + 600 +"px";
	if(nh == "0px" || nh == 0){
		nav.style.height = "100%";
		nav.style.transition = "1s";
	}else{
		nav.style.height = "0px";	
		nav.style.transition = "1s";
	}	
}

function ShowTip(e, obj, content) {
	var event = e ? e : window.event; 
	var mousePos = mouseCoords(event);
	var mX = mousePos.x; 
	var my = mousePos.y; 
	obj.style.display = 'block'; 
	if (content != null && content.length > 0) obj.innerHTML = content;
	obj.style.left = mX + 10 + "px";
	obj.style.top  = my + 10 + "px";
}

function HideTip(obj) { obj.style.display = 'none'; }

function mouseCoords(ev) {
	evev = ev || window.event;
	if (ev.pageX || ev.pageY) {
		return { x : ev.pageX, y : ev.pageY };
	} else {
		return {
			x : ev.clientX + document.body.scrollLeft - document.body.clientLeft,
			y : ev.clientY + document.body.scrollTop - document.body.clientTop 
		};
	}
}

function unShowFrame() {
	top.window.frames["title_top"].unShow();
	top.window.frames["menu"].unShow();
	document.body.scrollIntoView();
}

function ShowFrame() {
	top.window.frames["title_top"].show();
	top.window.frames["menu"].show();
}

/* OnClick事件触发提交
 * suffixStr  文件名后缀,支持多个,用';'隔开, null只查大小
 * errorIndex 提示语编号, 0只检查大小
 * isSuffix 检查文件名还是只检查后缀
 * fileType 文件类型,ring/backgroud/icon等
 */
function mSubmit(obj, fileid, suffixStr, errorIndex, isSuffix, fileType)
{
    var title = getTranslateContent("XSTR_LBL_GEN_WARNING", "Warning");
    var filesizeMax = 0;
    var fileSize = getUpgradeFileSizeByForm(obj);

    if (fileType)
    {
        filesizeMax = config[fileType];
    }

    if(fileid)
    {
        var filePath = document.getElementById(fileid).value;
        var filePathArr = filePath.split("\\");		
        var selectedFileName = filePathArr[filePathArr.length - 1];
        var selectedFileNameArr = selectedFileName.split(".");
        var selectedFileNameSuffix = selectedFileNameArr[selectedFileNameArr.length - 1];
        var Warn = 1;

        // 单个文件大于最大值filesizeMax不允许升级，提示错误
        if (filesizeMax>0 && fileSize>filesizeMax && selectedFileNameSuffix!="gz")
        {
            createDialog(title, 30, null, 300, 150, null);
            return;
        }    
        // 检查系统是否有足够空间存放该文件
        if (filesizeMax>0 && 0==isSystemHaveEnoughSpace(fileSize))
        {
            createDialog(title, 29, null, 300, 150, null);
            return;
        }
        // 文件名或后缀检查
        if (errorIndex>0 && suffixStr)
        {
            var suffixArr = suffixStr.split(";");
            // 只查后缀，则提取所选文件的后缀
            if (isSuffix == "TRUE")
            {		
                if (selectedFileNameSuffix=="gz" && selectedFileNameArr.length>=2)
                {
                    selectedFileName = selectedFileNameArr[selectedFileNameArr.length - 2] + "." + selectedFileNameArr[selectedFileNameArr.length - 1];
                }
                else
                {
                    selectedFileName = selectedFileNameArr[selectedFileNameArr.length - 1];
                }
            }
            // 判断所选文件或后缀是否在允许升级的suffixStr内
            for (var i=0; i<suffixArr.length; i++)
            {
                if (suffixArr[i] == selectedFileName)
                {
                    Warn = 0;
                    break;
                }
            }
    
            if(Warn == 1)
            {
                createDialog(title, errorIndex, null, 300, 150, suffixStr);
                return;
            }
            else
            {
                submitStyle(obj);
            }
        }
        else
        {
            submitStyle(obj);
        }
    }
    else
    {
        submitStyle(obj);
    }
}

// 获取表单中type='file'选择框，所选文件大小(byte)
function getUpgradeFileSizeByForm(form)
{
    var tagElements = form.getElementsByTagName('input');  
    
    for (var i = 0; i < tagElements.length; i++)
    {
        if (tagElements[i].type.toLowerCase()=="file" && typeof(tagElements[i].files)=="object" && tagElements[i].files[0])
        {
            return tagElements[i].files[0].size;
        }      
    }
    return 0;
}

function isSystemHaveEnoughSpace(fileSize)
{    
    var sysSpaceHttp;
    var sysSpace = "";
    var sAJax = new xAjax("GET", "SYS_StorageSpace_R.magicMark?now=" + new Date().getTime(), false);
    sAJax.send(null);
    sysSpaceHttp = sAJax.xmlHttp;
	
    if(sysSpaceHttp != null)
    {
        if(sysSpaceHttp.readyState == 4)
        {
            if(sysSpaceHttp.status == 200)
            {
                sysSpace = sysSpaceHttp.responseText;			
            }
        }
    }

    var memArr = sysSpace.split("/");
    // ROM信息获取失败，不做文件大小检查
    if (parseInt(memArr[1]) <= 0)
    {
        return 1;
    }

    // 剩余空间大小 减文件大小 小于总大小的10%
    if (parseInt(memArr[0])-fileSize/1024 < parseInt(memArr[1])/10)
    {
        return 0;
    }

    return 1;
}

document.write("<script language='javascript' src='xmlUtil.js'></script>"); 
var callsArray = null;
var callsXMLHttp;
function submitStyle(obj){
    if (-1 == callStateCheck())
    {
        return ;
    }

    submitForm(obj);	
}

function submitForm(obj)
{
	document.getElementById("navbar").style.display = "none";
	document.getElementById("showProcess").style.visibility = "visible";
	window.setTimeout(function() { obj.submit(); }, 10);
	unShowFrame();		
}

function callStateCheck()
{
    var calls = 0;
    var title = getTranslateContent("XSTR_LBL_GEN_WARNING", "Warning");

    if (1 == softwareUpdateByBaseFlagGet())
    {
        return 0;
    }
    
    getCallInfo();

    if (callsArray && callsArray[0])
    {
        calls = callsArray[0][0];
        if (calls > 0)
        {
            createDialog(title, 25, null, 300, 150);
            return -1;
        }
    }

    return 0;
}

function getCallInfo() {
    var callsAJax = new xAjax("GET", "callInfo.xml?now=" + new Date().getTime(), false);
    callsAJax.send(null);
    callsXMLHttp = callsAJax.xmlHttp;

    if (callsXMLHttp != null){
		if (4 == callsXMLHttp.readyState) {
			if (200 == callsXMLHttp.status) {
				callsArray = setXML2Array(loadXML(callsXMLHttp.responseText), "callInfo", new Array("calls"));
			} else if (0 != callsXMLHttp.status && callsXMLHttp != null){
				confirm(callsXMLHttp.readyState + "/" + callsXMLHttp.status + ": Fail to get calls, please refresh this page to try again!");
			}
		}
	}
}

function removeMessyCode(str){
    var lastUnicode = str.charCodeAt(str.length - 1);
    var secUnicode = str.charCodeAt(str.length - 2);
    if(secUnicode == 65533){
        str = str.substring(0, str.length - 2);
    }else if(lastUnicode == 65533){
        str = str.substring(0, str.length - 1);
    }

    return str;
}

function translate() {
	var spans   = document.getElementsByTagName("span");
	var opts    = document.getElementsByTagName("option");
	var inps    = document.getElementsByTagName("input");
	var strList = top.window.gStrList;
	var strId   = top.window.gStrId;
	var langId  = top.window.gLangId;
	var langCookie = new xCookie();
	var maxId   = langId.getItem("MAX_COLS");
	var curLang = 0;

	if (langId.getItem(langCookie.getCookie("CUR_LANG")) < maxId)	curLang = langId.getItem(langCookie.getCookie("CUR_LANG"));

	for (var i=0; i<spans.length; i++) {
		var id = spans[i].id;
		if (id.length > 0) { 
			var rowIdx = strId.getItem(id);
			if (rowIdx != null) {
				var content = strList[rowIdx][curLang];
				if (content != null && typeof(content) != "undefined" && content.length > 0) spans[i].innerHTML = content;
			}
		}
	}
	
	for (var i=0; i<opts.length; i++) {
		var id = opts[i].id;
		if (id.length > 0) {
			var rowIdx = strId.getItem(id);
			if (rowIdx != null) {
				var content = strList[rowIdx][curLang];
				if (content != null && typeof(content) != "undefined" && content.length > 0) opts[i].innerHTML = content;
			}
		}
	}
	
	for (var i=0; i<inps.length; i++) {
		var type = inps[i].getAttribute("type");
		if (type == "submit" || type == "button") {
			var lang = inps[i].lang;
			if (lang.length > 0) {
				var rowIdx = strId.getItem(lang);
				if (rowIdx != null) {
					var content = strList[rowIdx][curLang];
					if (content != null && typeof(content) != "undefined" && content.length > 0) inps[i].value = content;
				}
			}
		}
	}
    formSubmitEven();  //防止多次提交，跟翻译无关
}

function getTranslateContent(id, backup) {
	var strList = top.window.gStrList;
	var strId   = top.window.gStrId;
	var langId  = top.window.gLangId;
	var langCookie = new xCookie();
	var maxId   = langId.getItem("MAX_COLS");
	var curLang = 0;

	if (langId.getItem(langCookie.getCookie("CUR_LANG")) < maxId)	curLang = langId.getItem(langCookie.getCookie("CUR_LANG"));
	
	var res = backup;
	var enumId = strId.getItem(id);
	
	if (enumId) {
		var content = strList[enumId][curLang];
		if (content) res = content; 
		
	}

	return res;
}

function getErrorTranslate(id) {
	var strList = top.window.gErrorList;
	var strId   = top.window.gErrorId;
	var langId  = top.window.gErrorLangId;
	var langCookie = new xCookie();
	var maxId   = langId.getItem("MAX_COLS");
	var curLang = 0;
	if (langId.getItem(langCookie.getCookie("CUR_LANG")) < maxId)	curLang = langId.getItem(langCookie.getCookie("CUR_LANG"));

	var res = id;
	var enumId = strId.getItem(id);
	if (enumId !== undefined) {
		var content = strList[enumId][curLang];
        if (content)
        {
            res = content; 
        }
        else if (strList[enumId][0])
        {
            res = strList[enumId][0];
        }
        else
        {
            res = "Unknown ERROR.";
        }		
	}

	return res;
}

function checkAll(obj, name) {
	var chkState = obj.checked;
	var chkboxs = document.getElementsByName(name);
	
	for(var i=0; i<chkboxs.length; i++) {
		chkboxs[i].checked = chkState;
	}
}

function getCheckId(name) {
	var chkboxs = document.getElementsByName(name);
	var res = "";
	
	for (var i=0; i<chkboxs.length; i++) {
		if (chkboxs[i].checked) res += chkboxs[i].id + ";"; 
	}
	return res;
}

function getCheckValue(name) {
	var chkboxs = document.getElementsByName(name);
	var res = "";
	
	for (var i=0; i<chkboxs.length; i++) {
		if (chkboxs[i].checked) {
			var val = chkboxs[i].value;
			var info = new Array();
			
			if (val) {
				info = val.split(",");
				for (var j=0; j<info.length; j++) {
					if (info[j]) {
						if(res.length > 0) res += ";"; 
						res += info[j];
					}
				}
			}
		}
	}
	return res;
}

function delAllItem(name, nameId) {
	var strList = top.window.gStrList;
	var strId   = top.window.gStrId;
	var langId  = top.window.gLangId;
	var langCookie = new xCookie();
	var maxId   = langId.getItem("MAX_COLS");
	var curLang = 0;

	if (langId.getItem(langCookie.getCookie("CUR_LANG")) < maxId)	curLang = langId.getItem(langCookie.getCookie("CUR_LANG"));
	var msg = strList[strId.getItem("XSTR_MSG_DEL_ALL_CFM")][curLang] ? strList[strId.getItem("XSTR_MSG_DEL_ALL_CFM")][curLang] : "Are you sure to delete ALL ";
	var realName = name;
	if (nameId != null && typeof(nameId) != "undefined" && nameId.length > 0) {
		realName = strList[strId.getItem(nameId)][curLang] ? strList[strId.getItem(nameId)][curLang] : name;
	}
	if (confirm(msg + realName + "?")) return true;

	return false;
}

function viewSuspend(obj) {
	var scrollTop = document.documentElement.scrollTop || document.body.scrollTop;

	if (scrollTop < 30) {
		obj.style.position = 'relative';
	} else if (scrollTop > 75) {
		obj.style.position = 'fixed';
		obj.style.top = 0;
	}
}



function setLineOptions(maxLine,lineName) {
	var lineStr = "";
	maxLine = parseInt(maxLine);
	alert(maxLine+1);
	for (var i=1; i<maxLine+1; i++)	lineStr += "<option value='" + i + "'>" +lineName+" "+i+ "</option>";
	document.write(lineStr);
}

function initDefaultLine(curLineName, curSelectName) {
	var lineNum = document.getElementById(curLineName).value;
	document.getElementById(curSelectName).options[lineNum].selected=true;
}

function changeDefaultLine(curLineName, curSelectName) {
	var lineNum = document.getElementById(curSelectName).value;
	document.getElementById(curLineName).value=lineNum;
}

function applyEven(){
	var btns = document.getElementsByClassName("btninput");
	for(var i=0; i<btns.length; i++){
		var btnVal = btns[i].value;
		if(btnVal == "Apply"){
            btns[i].setAttribute("onclick","btnDisabled(this)");
		}
	}
}

function formSubmitEven(){
    var forms = document.getElementsByTagName("form");
    for(var i=0; i<forms.length; i++){
        var form = forms[i];
        form.onsubmit = function(){
        	var isSubmit = this.getAttribute("isSubmit");
        	if(isSubmit == null){
        		this.setAttribute("isSubmit", "true");
			}else{
                return false;
			}
        }
    }
}

function changeLetterSpace(obj) {
    var lang = obj.value;
    if(lang == "cn"){
        document.body.style.letterSpacing = "1px";
    }
}

if (!document.getElementsByClassName) {
    document.getElementsByClassName = function (className, element) {
        var children = (element || document).getElementsByTagName('*');
        var elements = new Array();
        for (var i = 0; i < children.length; i++) {
            var child = children[i];
            var classNames = child.className.split(' ');
            for (var j = 0; j < classNames.length; j++) {
                if (classNames[j] == className) {
                    elements.push(child);
                    break;
                }
            }
        }
        return elements;
    };
}

//加密表单中 type==password的value值 T12902
function formPswdEncryption(form)
{
    var tagElements = form.getElementsByTagName('input');  
    
    for (var i = 0; i < tagElements.length; i++)
    {
        if (tagElements[i].type.toLowerCase() == "password")
        {
            if (tagElements[i].value && tagElements[i].value.length!=0)
            {
                tagElements[i].value = ENCODE_BASE64_PREFIX + base64encode(tagElements[i].value);
            }
        }
      
    } 
    
}

