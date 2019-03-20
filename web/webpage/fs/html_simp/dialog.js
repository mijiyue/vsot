//	createDialog function need three parameter (title, flag, infos)
//	-title is the title of dialog
//	-flag  is identify label
//	-infos is a entry(JSON) of information need from external

var gFlag 		 = -1;
var WEBDIAL 	 = 0;
var REBOOT 		 = 1;
var CLEARCONF 	 = 2;
var CTCDIALOG    = 3;
var ADDBLACKLIST = 4;
var ADDGROUP 	 = 5;
var ADDWHITELIST = 6;
var CLEARSELCONF = 7;
var ADDDOORPHONELIST = 8;
var CONTACTSADDWHITELIST = 9;
var CALLLOGADDWHITELIST = 10;
var ADDCALLBARRING = 11;
var RESET = 12;
var WARN = 13;
var SECURITY = 14;
var RINGUPGRADE = 15;
var PICTUREUPGRADE = 16;
var CLOUDPBOOKADDWHITELIST = 17;
var DELECTSOFTKEYPAGE = 18;
var SIZEERROR = 19;
var VERIFY = 20;
var SELECTDSSKEY = 21;
var DOT1XCA = 22;
var DOT1XCLIENT = 23;
var UPGRADE = 24;
var TALKINGCANNOTUPDATE = 25;
var CLIENT_CERT = 26;
var DSSICONUPGRADE = 27;
var AUTO_PROVISION = 28;
var NOTENOUGHSPACE = 29;
var FILELARGE = 30;
var INPUTIP = 31;

var dialogWidth  = 0;
var dialogHeight = 0;

var phb_idx      = 0;
var phb_groups   = null;
var phb_groupIds = null;
var phb_isModify = false;

var cse_idx = 0;
var cse_isModify = false;

function setPHBIdx(val) 	 { phb_idx = val; }
function getPHBIdx()    	 { return phb_idx; }

function setPHBGroups(grps)  { phb_groups = grps; }
function getPHBGroups()      { return phb_groups; }

function setPHBGrpIds(gIds)  { phb_groupIds = gIds; }
function getPHBGrpIds()      { return phb_groupIds; }

function setPHBIsModify(val) { phb_isModify = val; }
function getPHBIsModify()    { return phb_isModify; }

function setCSEIsModify(val) { cse_isModify = val; }
function getCSEIsModify()    { return cse_isModify; }

function setCSEIdx(val)  { cse_idx = val; }
function getCSEIdx()     { return cse_idx; }

function createDialog(title, flag, infos, dw, dh, filename) {
	gFlag  		  = flag;
	dialogWidth   = dw;
	dialogHeight  = dh;
	
	if (gFlag == WEBDIAL) {
		buildFactory(title);

		var dialNum = document.getElementById("num");
		var lines   = document.getElementsByName("lineGrp");
		
		dialNum.focus();
		dialNum.select();
		
		if (infos.callNum) 		 dialNum.value = infos.callNum; 
		for (var i=0; i<lines.length; i++) {
			lines[i].checked = false;
			if (!infos.callLine) {
				lines[0].checked = true;
			} else if ((i + 1) == infos.callLine) {
				lines[i].checked = true;
			}
		}
	} else if (gFlag == CTCDIALOG) {
		setPHBIsModify(false);
		setPHBGroups(infos.grps);
		setPHBGrpIds(infos.grpIds);
		if (infos.cId) {
			setPHBIdx(infos.cId);
			setPHBIsModify(true);
		}

		buildFactory(title);
		
		var ctcName = document.getElementById("addContact_Name");
		ctcName.value = infos.cName;
		ctcName.focus();
		ctcName.select();
		document.getElementById("addContact_Tel1").value = infos.tel1;
		document.getElementById("addContact_Tel2").value = infos.tel2;
		document.getElementById("addContact_Tel3").value = infos.tel3;
		if (infos.ring && infos.ring != "Default") {
			//document.getElementById("addContact_Ring").options[infos.ring].selected = true;
			document.getElementById("addContact_Ring").value = infos.ring;
		}
		if (infos.selGrp) {
			var selGrp  = infos.selGrp.split(",");
			var grpList = document.getElementsByName("grpboxs");
			
			for (var i=0; i<grpList.length; i++) {
				for (var j=0; j<selGrp.length; j++) {
					if (grpList[i].value == selGrp[j]) grpList[i].checked = true;
				}
			}
		}
	}else if (gFlag == ADDGROUP) {
		setPHBIsModify(false);;
		if (infos.gName) {
			setPHBIdx(infos.gid);
			setPHBIsModify(true);
		}
		
		buildFactory(title);
		
		var groupName = document.getElementById("addGroup_Name");
		groupName.value = infos.gName;
		document.getElementById("addGroup_Name").focus();
		if (infos.gring && infos.gring != "Default") {
			document.getElementById("addGroup_Ring").value = infos.gring;
		}
	}else {
		buildFactory(title,filename);
		switch(gFlag) {
			case ADDBLACKLIST:
				document.getElementById("addBlackList_Num").focus();
				break;
			case ADDCALLBARRING:
				document.getElementById("addRestrictOut_Num").focus();
				break;
			case ADDWHITELIST:
				document.getElementById("addWhiteList_Num").focus();
				break;
			case ADDDOORPHONELIST:
				setCSEIsModify(false);
				if (infos!= null){
					if (infos.cid) {
						setCSEIdx(infos.cid);
						setCSEIsModify(true);
					}
				}
				document.getElementById("addDoorphoneList_Name").focus();
				document.getElementById("addDoorphoneList_Name").value = infos.ctitle;
				document.getElementById("addDoorphoneList_Num").value = infos.cnumber;
				if (infos.cline && infos.cline != "IP Direct") {
					document.getElementById("addDoorphoneList_Line").options[infos.cline].selected = true;
				}
				document.getElementById("addDoorphoneList_AccessCodec").value = infos.caccess_codec;
				document.getElementById("addDoorphoneList_Password").value = infos.cpassword;
				
				break								
		}
	}
	
	document.onkeyup = keyUpEvent;
	translate();
}

//=====================dialog build===============================
function buildFactory(title,filename) {
	var frame   = createFrame();
	var bg      = createFrameBG();
	var content = createContent(filename);
	var head    = createHead(title);
	var buts    = createButton();
	var dialog  = document.createElement("div");

	dialog.style.width           = dialogWidth  + "px";
	dialog.style.height          = dialogHeight + "px";
	dialog.style.backgroundColor = "#EEF6F8";
	dialog.style.border          = "1px solid #000";
	dialog.style.boxShadow       = "0 0 2px #f00";
	dialog.style.zIndex     	 = "999";
	dialog.style.position		 = "fixed";
	dialog.style.marginLeft 	 = "40%";
	dialog.style.marginTop  	 = "40px";
	dialog.setAttribute("class","upbox");
	
	dialog.appendChild(head);
	dialog.appendChild(content);
	dialog.appendChild(buts);
	
	frame.appendChild(dialog);
	document.body.appendChild(frame);
	document.body.appendChild(bg);

	unShowFrame();
}

function createFrame() {
	var frame = document.createElement("div");
	
	frame.setAttribute("id", "dFrame");
	frame.style.width    = document.body.clientWidth  + "px";
	frame.style.height   = document.body.clientHeight + 150 + "px";
	frame.style.margin   = "0 auto";
	frame.style.top      = "0px";
	frame.style.left     = "0px";
	frame.style.position = "absolute";
	frame.style.zIndex   = "200";
	frame.style.overflow = "hidden";
	
	return frame;
}

function createFrameBG() {
	var bg = document.createElement("div");
	
	bg.setAttribute("id", "dBg");
	bg.style.width  		 = document.body.clientWidth  + "px";
	bg.style.height 		 = document.body.clientHeight + 150 + "px";
	bg.style.margin 		 = "0 auto";
	bg.style.top 			 = "0px";
	bg.style.left 			 = "0px";
	bg.style.position 	 	 = "absolute";
	bg.style.backgroundColor = "#EEF6F8";
	bg.style.zIndex 		 = "100";
	bg.style.filter 		 = "alpha(opacity=60)";
	bg.style.opacity 		 = 0.6;
	
	return bg;
}

function createHead(title) {
	var head = document.createElement("h1");
	
	head.style.margin     = "0 auto";
	head.style.width 	  = dialogWidth  + "px";
	head.style.height 	  = "30px";
	head.style.paddingTop = "5px";
	head.style.textAlign  = "center";
	head.style.background = "#dcdcdc";
	head.style.color      = "#f00";
	head.style.fontSize   = "16px";
	head.innerHTML        = title;
	
	return head;
}

function createButton() {
	var buts = document.createElement("div");
	
	buts.style.width      = (dialogWidth - 20) + "px";
	buts.style.height     = "30px";
	buts.style.marginTop  = "10px";
	buts.style.marginLeft = "10px";
	buts.setAttribute("class","btn_wrap");
	buts.innerHTML = "<div style='float:right; width:200px;' class='box_btn'>"
				   + "	<input type='button' lang='XSTR_LBL_GEN_OK' value='OK' style='float:left; width:80px;' onclick='clickListener()'/>"
				   + "	<input type='button' lang='XSTR_LBL_GEN_CANCEL' value='Cancel' style='float:right; margin-right:20px; width:80px;' onclick='hiddenDialog()'/>"
				   + "</div>";
	
	return buts;	
}

function createContent(filename) {
	var content    = document.createElement("div");
	var contentTxt = "";
	
	switch(gFlag) {
		case WEBDIAL:
            contentTxt = "<div style='width:100%; text-align:center;'>"
                       + "  <table style='margin-left:30px;'>"
                       + "      <tr>"
                       + "          <td style='text-align:right;' class='width30'>"
                       + "              <span id='XSTR_LBL_GEN_NUMBER'>Number</span>:"
                       + "          </td>"
                       + "          <td class='width70'>"
                       + "              <input type='text' id='num' style='width:120px; text-align:center; margin-left:15px;'/>"
                       + "          </td>"
                       + "      </tr>"
                       + "      <tr>"
                       + "          <td style='text-align:right;' class='width30'>"
                       + "              <span id='XSTR_LBL_GEN_BOL'>Line</span>:"
                       + "          </td>"
                       + "          <td class='width70'>"
                       + "              <select name='lineGrp' style='width:125px; margin-left:15px;'>"
                       + "                  <!$%DB_PhoneLineEntryInit#$> "
                       + "                  <!$%REPEAT(BEGIN, 1, DB_PhoneLineEntryLen_R)#$ >"
                       + "                  <option value='$%DB_PhoneLineIndex_R#$'>$%DB_PhoneLineProtocol_R#$</option>"
                       + "                  <!$%DB_PhoneLineIndexPlusPlus#$> "
                       + "                  <!$%REPEAT(END)#$>"
                       + "              </select>"
                       + "          </td>"
                       + "      </tr>"
                       + "  </table>"
                       + "</div>";
			break;
		case REBOOT:
			contentTxt = "<div style='width:100%; text-align:center;'>"
					   + "	<span id='XSTR_MSG_REBOOT_CFM'>Do you want to reboot ?</span>"
					   + "</div>";
			break;
        case RESET:
			contentTxt = "<div style='width:100%; text-align:center;'>"
					   + "	<span id='XSTR_MSG_RESET_CFM'>Are you sure reset Phone?</span>"
					   + "</div>";
			break;
		case CLEARCONF:	
			contentTxt = "<div style='width:100%; text-align:left; font-size:14px;'>"
					   + "	<span id='XSTR_MSG_FACTORY_RST'>This factory data reset will erase all data from your phone's internal storage,including: accounts settings, call history and contacts. Continue?</span>"
					   + "</div>";
			break;
		case CTCDIALOG:
			contentTxt = "<div style='width:100%; text-align:center;'>"
					   + "	<table style='margin-left:30px;'>"
					   + "		<tr>"
					   + "			<td style='text-align:right;' class='width50'>"
					   + "				<span id='XSTR_LBL_GEN_NAME'>Name</span>:"
					   + "			</td>"
					   + "			<td class='width50'>"
					   + "				<input type='text' id='addContact_Name' style='width:120px; text-align:center; margin-left:15px;'/>"
					   + "			</td>"
					   + "		</tr>"
					   + "		<tr>"
					   + "			<td style='text-align:right;' class='width50'>"
					   + "				<span id='XSTR_LBL_PB_PHONE'>Phone</span>:"
					   + "			</td>"
					   + "			<td class='width50'>"
					   + "				<input type='text' id='addContact_Tel1' style='width:120px; text-align:center; margin-left:15px;'/>"
					   + "			</td>"
					   + "		</tr>"
					   + "		<tr>"
					   + "			<td style='text-align:right;' class='width50'>"
					   + "				<span id='XSTR_LBL_PB_PHONE1'>Phone1</span>:"
					   + "			</td>"
					   + "			<td class='width50'>"
					   + "				<input type='text' id='addContact_Tel2' style='width:120px; text-align:center; margin-left:15px;'/>"
					   + "			</td>"
					   + "		</tr>"
					   + "		<tr>"
					   + "			<td style='text-align:right;' class='width50'>"
					   + "				<span id='XSTR_LBL_PB_PHONE2'>Phone2</span>:"
					   + "			</td>"
					   + "			<td class='width50'>"
					   + "				<input type='text' id='addContact_Tel3' style='width:120px; text-align:center; margin-left:15px;'/>"
					   + "			</td>"
					   + "		</tr>"
					   + "		<tr>"
					   + "			<td style='text-align:right;' class='width50'>"
					   + "				<span id='XSTR_LBL_GEN_BOL'>Line</span>:"
					   + "			</td>"
					   + "			<td class='width50'>"
					   + '              <select id="addContact_Line" style="width:125px; margin-left:15px;">'
                       + '                  <!$%DB_PhoneLineEntryInit#$> '
                       + '                 	<!$%REPEAT(BEGIN, 1, DB_PhoneLineEntryLen_R)#$ >'
                       + '                  <option value="$%DB_PhoneLineIndex_R#$" >$%DB_PhoneLineProtocol_R#$</option>'
                       + '                  <!$%DB_PhoneLineIndexPlusPlus#$> '
                       + '           	    <!$%REPEAT(END)#$>'
                       + '              </select>'
					   + "			</td>"
					   + "		</tr>"
					   + "		<tr>"
					   + "			<td style='text-align:right;' class='width50'>"
					   + "				<span id='XSTR_LBL_GEN_RING'>Ring</span>:"
					   + "			</td>"
					   + "			<td class='width50'>"
					   + '              <select id="addContact_Ring" style="width:125px; margin-left:15px;">'					   
                       + '                  <option value="Default">Default</option>'
                       + '                  <!$%addPbkRingEntryInit#$> '
                       + '                 	<!$%REPEAT(BEGIN, 1, addPbkRingLen_R)#$ >'
                       + '                  <option value="$%addContact_Ring#$" >$%addPbkRingProtocol_R#$</option>'
                       + '                  <!$%addPbkRingIndexPlusPlus#$> '
                       + '           	    <!$%REPEAT(END)#$>'
                       + '              </select>'
					   + "			</td>"
					   + "		</tr>"
					   + "		<tr style='height:70px;'>"
					   + "			<td style='text-align:right;' class='width50'>"
					   + "				<span style='margin-top:0px;' id='XSTR_LBL_GROUP'>group</span>:"
					   + "			</td>"
					   + "			<td class='width50'>"
					   + "				<div style='border:1 solid #000; width:130px; max-height:75px; overflow:auto; margin-left:15px; background-color:#f00;'>"
					   + 					getGrpsStr()
					   + "				</div>"
					   + "			</td>"
					   + "		</tr>"
					   + "	</table>"
					   + "</div>";
			break;
		case ADDBLACKLIST:
			contentTxt = "<div style='width:100%; text-align:center;'>"
					   + "	<table>"
					   + "		<tr>"
					   + "			<td style='text-align:right;' class='width50'>"
					   + "				<span id='XSTR_LBL_GEN_NUMBER'>Number</span>:"
					   + "			</td>"
					   + "			<td class='width50'>"
					   + "				<input type='text' id='addBlackList_Num' style='width:120px; text-align:center; margin-left:15px;'/>"
					   + "			</td>"
					   + "		</tr>"
					   + "		<tr>"
					   + "			<td style='text-align:right;' class='width50'>"
					   + "				<span id='XSTR_LBL_GEN_BOL'>On Line</span>:"
					   + "			</td>"
					   + "			<td class='width50'>"
					   + "				<select id='addBlackList_Line' style='width:125px; margin-left:15px;'>"
                       + '                  <!$%DB_PhoneLineEntryInit#$> '
                       + '                 	<!$%REPEAT(BEGIN, 1, DB_PhoneLineEntryLen_R)#$ >'
                       + '                  <option value="$%DB_PhoneLineIndex_R#$" >$%DB_BlackListLineProtocol_R#$</option>'
                       + '                  <!$%DB_PhoneLineIndexPlusPlus#$> '
                       + '           	    <!$%REPEAT(END)#$>'
					   + "				</select>"
					   + "			</td>"
					   + "		</tr>"
					   + "		<tr>"
					   + "			<td style='text-align:right;' class='width50'>"
					   + "				<span id='XSTR_LBL_GEN_NUM_PREFIX'>Number/Prefix</span>:"
					   + "			</td>"
					   + "			<td class='width50'>"
					   + "				<select id='addBlackPhonePrefix' style='width:125px; margin-left:15px;'>"
					   + "					<option id='XSTR_LBL_GEN_NUMBER' value='0'>Number</option>"
					   + "					<option id='XSTR_LBL_GEN_PREFIX' value='1'>Prefix</option>"
					   + "				</select>"
					   + "			</td>"
					   + "		</tr>"
					   + "	</table>"
					   + "</div>";
			break;
		case ADDCALLBARRING:
			contentTxt = "<div style='width:100%; text-align:center;'>"
					   + "	<table>"
					   + "		<tr>"
					   + "			<td style='text-align:right;' class='width50'>"
					   + "				<span id='XSTR_LBL_GEN_NUMBER'>Number</span>:"
					   + "			</td>"
					   + "			<td class='width50'>"
					   + "				<input type='text' id='addRestrictOut_Num' style='width:120px; text-align:center; margin-left:15px;'/>"
					   + "			</td>"
					   + "		</tr>"
					   + "		<tr>"
					   + "			<td style='text-align:right;' class='width50'>"
					   + "				<span id='XSTR_LBL_GEN_BOL'>On Line</span>:"
					   + "			</td>"
					   + "			<td class='width50'>"
					   + "				<select id='addRestrictOut_Line' style='width:125px; margin-left:15px;'>"
                       + '                  <!$%DB_PhoneLineEntryInit#$> '
                       + '                 	<!$%REPEAT(BEGIN, 1, DB_PhoneLineEntryLen_R)#$ >'
                       + '                  <option value="$%DB_PhoneLineIndex_R#$" >$%DB_BlackListLineProtocol_R#$</option>'
                       + '                  <!$%DB_PhoneLineIndexPlusPlus#$> '
                       + '           	    <!$%REPEAT(END)#$>'
					   + "				</select>"
					   + "			</td>"
					   + "		</tr>"
					   + "		<tr>"
					   + "			<td style='text-align:right;' class='width50'>"
					   + "				<span id='XSTR_LBL_GEN_NUM_PREFIX'>Number/Prefix</span>:"
					   + "			</td>"
					   + "			<td class='width50'>"
					   + "				<select id='addRestrictOutPrefix' style='width:125px; margin-left:15px;'>"
					   + "					<option id='XSTR_LBL_GEN_NUMBER' value='0'>Number</option>"
					   + "					<option id='XSTR_LBL_GEN_PREFIX' value='1'>Prefix</option>"
					   + "				</select>"
					   + "			</td>"
					   + "		</tr>"
					   + "	</table>"
					   + "</div>";
			break;
		case ADDGROUP:
			contentTxt = "<div style='width:100%; text-align:center;'>"
					   + "	<table>"
					   + "		<tr>"
					   + "			<td style='text-align:right;' class='width50'>"
					   + "				<span id='XSTR_LBL_GEN_GRP_NAME'>New Group Name</span>:"
					   + "			</td>"
					   + "			<td class='width50'>"
					   + "				<input type='text' id='addGroup_Name' style='width:120px; text-align:center; margin-left:15px;'/>"
					   + "			</td>"
					   + "		</tr>"
					   + "		<tr>"
					   + "			<td style='text-align:right;' class='width50'>"
					   + "				<span id='XSTR_LBL_GEN_RING'>Ring</span>:"
					   + "			</td>"
					   + "			<td class='width50'>"
					   + '              <select id="addGroup_Ring" style="width:125px; margin-left:15px;">'					   
                       + '                  <option>Default</option>'
                       + '                  <!$%addPbkRingEntryInit#$> '
                       + '                 	<!$%REPEAT(BEGIN, 1, addPbkRingLen_R)#$ >'
                       + '                  <option value="$%addGroup_Ring#$" >$%addPbkRingProtocol_R#$</option>'
                       + '                  <!$%addPbkRingIndexPlusPlus#$> '
                       + '           	    <!$%REPEAT(END)#$>'
                       + '              </select>'
					   + "			</td>"
					   + "		</tr>"
					   + "	</table>"
					   + "</div>";
			break;	
			
			case ADDWHITELIST:
			contentTxt = "<div style='width:100%; text-align:center;'>"
					   + "	<table>"
					   + "		<tr>"
					   + "			<td style='text-align:right;' class='width50'>"
					   + "				<span id='XSTR_LBL_GEN_NUMBER'>Number</span>:"
					   + "			</td>"
					   + "			<td class='width50'>"
					   + "				<input type='text' id='addWhiteList_Num' style='width:120px; text-align:center; margin-left:15px;'/>"
					   + "			</td>"
					   + "		</tr>"
					   + "		<tr>"
					   + "			<td style='text-align:right;' class='width50'>"
					   + "				<span id='XSTR_LBL_GEN_AOL'>On Line</span>:"
					   + "			</td>"
					   + "			<td class='width50'>"
					   + "				<select id='addWhiteList_Line' style='width:125px; margin-left:15px;'>"
                       + '                  <!$%DB_PhoneLineEntryInit#$> '
                       + '                 	<!$%REPEAT(BEGIN, 1, DB_PhoneLineEntryLen_R)#$ >'
                       + '                  <option value="$%DB_PhoneLineIndex_R#$" >$%DB_BlackListLineProtocol_R#$</option>'
                       + '                  <!$%DB_PhoneLineIndexPlusPlus#$> '
                       + '           	    <!$%REPEAT(END)#$>'
					   + "				</select>"
					   + "			</td>"
					   + "		</tr>"
					   + "		<tr>"
					   + "			<td style='text-align:right;' class='width50'>"
					   + "				<span id='XSTR_LBL_GEN_CTP'>WhiteList Type</span>:"
					   + "			</td>"
					   + "			<td class='width50'>"
					   + "				<select id='addWhiteList_Type' style='width:125px; margin-left:15px;'>"
					   + "					<option id='XSTR_LBL_GEN_ALL' value='0'>All</option>"
					   + "					<option id='XSTR_LBL_TYPE_DND' value='1'>DND</option>"
					   + "					<option id='XSTR_LBL_TYPE_FWD' value='2'>FWD</option>"
					   + "				</select>"
					   + "			</td>"
					   + "		</tr>"
					   + "		<tr>"
					   + "			<td style='text-align:right;' class='width50'>"
					   + "				<span id='XSTR_LBL_GEN_NUM_PREFIX'>Number/Prefix</span>:"
					   + "			</td>"
					   + "			<td class='width50'>"
					   + "				<select id='addWhiteListPrefix' style='width:125px; margin-left:15px;'>"
					   + "					<option id='XSTR_LBL_GEN_NUMBER' value='0'>Number</option>"
					   + "					<option id='XSTR_LBL_GEN_PREFIX' value='1'>Prefix</option>"
					   + "				</select>"
					   + "			</td>"
					   + "		</tr>"
					   + "	</table>"
					   + "</div>";
			break;
			case CLEARSELCONF:	
			contentTxt = "<div style='width:100%; text-align:left; font-size:14px;'>"
					   + "	<span id='XSTR_MSG_FACTORY_RST'>This factory data reset will erase the data from your phone's internal storage. Continue?</span>"
					   + "</div>";
			break;
			
			case ADDDOORPHONELIST:
			contentTxt = "<div style='width:100%; text-align:center;'>"
					   + "	<table>"
					   + "		<tr>"
					   + "			<td style='text-align:right;' class='width50'>"
					   + "				<span id='XSTR_LBL_DOORPHONE_TITLE'>Title</span>:"
					   + "			</td>"
					   + "			<td class='width50'>"
					   + "				<input type='text' id='addDoorphoneList_Name' style='width:120px; text-align:center; margin-left:15px;'/>"
					   + "			</td class='width50'>"
					   + "		</tr>"
					   + "		<tr>"
					   + "			<td style='text-align:right;' class='width50'>"
					   + "				<span id='XSTR_LBL_DOORPHONE_NUMBER'>Number</span>:"
					   + "			</td>"
					   + "			<td class='width50'>"
					   + "				<input type='text' id='addDoorphoneList_Num' style='width:120px; text-align:center; margin-left:15px;'/>"
					   + "			</td>"
					   + "		</tr>"					   
					   + "		<tr>"
					   + "			<td style='text-align:right;' class='width50'>"
					   + "				<span id='XSTR_LBL_LINE'>Line</span>:"
					   + "			</td>"
					   + "			<td class='width50'>"
					   + "				<select id='addDoorphoneList_Line' style='width:125px; margin-left:15px;'>"
					   + "					<option id='' value='0'>IP Direct</option>"
                       + '                  <!$%SIP_PhoneLineEntryInit#$> '
                       + '                 	<!$%REPEAT(BEGIN, 1, SIP_PhoneLineEntryLen_R)#$ >'
                       + '                  <option value="$%SIP_PhoneLineIndex_R#$" >$%SIP_PhoneLineProtocol_R#$</option>'
                       + '                  <!$%SIP_PhoneLineIndexPlusPlus#$> '
                       + '           	    <!$%REPEAT(END)#$>'
					   + "				</select>"
					   + "			</td>"
					   + "		</tr>"
					   + "		<tr>"
					   + "			<td style='text-align:right;' class='width50'>"
					   + "				<span id='XSTR_LBL_ACCESS_CODE'>Access Codec</span>:"
					   + "			</td>"
					   + "			<td class='width50'>"
					   + "				<input type='password' id='addDoorphoneList_AccessCodec' style='width:120px; text-align:center; margin-left:15px;'/>"
					   + "			</td>"
					   + "		</tr>"
					   + "		<tr>"
					   + "			<td style='text-align:right;' class='width50'>"
					   + "				<span id='XSTR_LBL_GEN_PWD'>Password</span>:"
					   + "			</td>"
					   + "			<td class='width50'>"
					   + "				<input type='password' id='addDoorphoneList_Password' style='width:120px; text-align:center; margin-left:15px;'/>"
					   + "			</td>"
					   + "		</tr>"					   
					   + "	</table>"
					   + "</div>";
			break;		
			case CONTACTSADDWHITELIST:
			case CLOUDPBOOKADDWHITELIST:
			contentTxt = "<div style='width:100%; text-align:center;'>"
					   + "	<table>"
					   + "		<tr>"
					   + "			<td style='text-align:right;' class='width50'>"
					   + "				<span id='XSTR_LBL_GEN_CTP'>WhiteList Type</span>:"
					   + "			</td>"
					   + "			<td class='width50'>"
					   + "				<select id='addWhiteList_Type' style='width:125px; margin-left:15px;'>"
					   + "					<option id='XSTR_LBL_GEN_ALL' value='0'>All</option>"
					   + "					<option id='XSTR_LBL_TYPE_DND' value='1'>DND</option>"
					   + "					<option id='XSTR_LBL_TYPE_FWD' value='2'>FWD</option>"
					   + "				</select>"
					   + "			</td>"
					   + "		</tr>"
					   + "	</table>"
					   + "</div>";
			break;
			case CALLLOGADDWHITELIST:
			contentTxt = "<div style='width:100%; text-align:center;'>"
					   + "	<table>"
					   + "		<tr>"
					   + "			<td style='text-align:right;' class='width50'>"
					   + "				<span id='XSTR_LBL_GEN_CTP'>WhiteList Type</span>:"
					   + "			</td>"
					   + "			<td class='width50'>"
					   + "				<select id='addWhiteList_Type' style='width:125px; margin-left:15px;'>"
					   + "					<option id='XSTR_LBL_GEN_ALL' value='0'>All</option>"
					   + "					<option id='XSTR_LBL_TYPE_DND' value='1'>DND</option>"
					   + "					<option id='XSTR_LBL_TYPE_FWD' value='2'>FWD</option>"
					   + "				</select>"
					   + "			</td>"
					   + "		</tr>"
					   + "	</table>"
					   + "</div>";
			break;
			case WARN:
			contentTxt = "<div style='width:100%; text-align:center;'>"
					   + "	<span id='XSTR_LBL_UPDATE_CERT_WARNING'>Please select </span>"+ filename+"!"
					   + "</div>";
			break;
			case SECURITY:
			contentTxt = "<div style='width:100%; text-align:center;'>"
					   + "<span id='XSTR_LBL_UPDATE_CLIENT_ERROR_HEAD'>The selected file is </span>"+ filename +"<span id='XSTR_LBL_UPDATE_CLIENT_WARN_TAIL'> Certificate,Are you sure Upgrade?</span>"
					   + "</div>";
			break;
			case RINGUPGRADE:
			contentTxt = "<div style='width:100%; text-align:center;'>"
					   + "	<span id='XSTR_LBL_UPDATE_FILE_SUFFIX'>Please select a file with a suffix</span> 'wav'."
					   + "</div>";
			break;
			case PICTUREUPGRADE:
			contentTxt = "<div style='width:100%; text-align:center;'>"
					   + "	<span id='XSTR_LBL_UPDATE_FILE_SUFFIX'>Please select a file with a suffix</span> 'bmp'."
					   + "</div>";
			break;
			case DSSICONUPGRADE:
			contentTxt = "<div style='width:100%; text-align:center;'>"
					   + "	<span id='XSTR_LBL_UPDATE_FILE_SUFFIX'>Please select a file with a suffix</span>"+ filename+ "."
					   + "</div>";
			break;
			case FILELARGE:
			contentTxt = "<div style='width:100%; text-align:center;'>"
					   + "	<span id='XSTR_LBL_UPDATE_FILE_LARGE'>The upload size is too large and will not be uploaded.</span>"
					   + "</div>";
			break;
			case NOTENOUGHSPACE:
			contentTxt = "<div style='width:100%; text-align:center;'>"
					   + "	<span id='XSTR_LBL_UPDATE_SYS_NOT_ENOUGH_SPACE'>System is not enough space, please delete other files if you want to continue upgrading files.</span>"
					   + "</div>";
			break;
			case DELECTSOFTKEYPAGE:
			contentTxt = "<div style='width:100%; text-align:center;'>"
				+ "	<span id=''>Are you sure to delete this page?</span>"
				+ "</div>";
			break;
        	case SIZEERROR:
            contentTxt = "<div style='width:100%; text-align:center;'>"
                + "	<span id=''>Size Error</span>"
                + "</div>";
            break;
        	case VERIFY:
            contentTxt = "<div style='width:100%; text-align:center;'>"
                + "	<table>"
                + "		<tr>"
                + "			<td style='text-align:right;'>"
                + "				<span id='XSTR_LBL_IP_CAMERA_USER'>User</span>:"
                + "			</td>"
                + "			<td>"
                + "				<input type='text' id='dataUserName' style='width:120px; text-align:center; margin-left:15px;'/>"
                + "			</td>"
                + "		</tr>"
                + "		<tr>"
                + "			<td style='text-align:right;'>"
                + "				<span id='XSTR_LBL_IP_CAMERA_PASSWORD'>Password</span>:"
                + "			</td>"
                + "			<td>"
                + "				<input type='password' id='dataPassword' style='width:120px; text-align:center; margin-left:15px;'/>"
                + "			</td>"
                + "		</tr>"
                + "	</table>"
                + "</div>";
            break;
        case SELECTDSSKEY:
            contentTxt = "<div style='width:100%; text-align:center;'>"
                + "	<table>"
                + "		<tr>"
                + "			<td style='text-align:right;'>"
                + "				<span id=''>Page</span>:"
                + "			</td>"
                + "			<td>"
                + "				<select id='dsskeyPage' style='width:120px;margin-left:15px;'>"
                + "				</select>"
                + "			</td>"
                + "		</tr>"
                + "		<tr>"
                + "			<td style='text-align:right;'>"
                + "				<span id=''>Number</span>:"
                + "			</td>"
                + "			<td>"
                + "				<select id='dsskeyName' style='width:120px;margin-left:15px;'>"
                + "				</select>"
                + "			</td>"
                + "		</tr>"
                + "		<tr>"
                + "			<td style='text-align:right;'>"
                + "				<span id=''>Name</span>:"
                + "			</td>"
                + "			<td>"
                + "				<input type='text' id='inputName' class='text' style='width:120px !important; min-width: 80px !important; text-align:center; margin-left:15px;'/>"
                + "			</td>"
                + "		</tr>"
                + "	</table>"
                + "</div>";
            break;
			case DOT1XCA:
			contentTxt = "<div style='width:100%; text-align:center;'>"
					   + "	<span id='XSTR_LBL_UPDATE_FILE_SUFFIX'>Please select a file with a suffix</span> 'pem-DOT1X_CA-'."
					   + "</div>";
			break;
			case DOT1XCLIENT:
			contentTxt = "<div style='width:100%; text-align:center;'>"
					   + "	<span id='XSTR_LBL_UPDATE_FILE_SUFFIX'>Please select a file with a suffix</span> 'pem-DOT1X_CLIENT-'."
					   + "</div>";
			break;
    		case UPGRADE:
    			contentTxt = "<div style='width:100%; text-align:center;'>"
    					   + "	<span id='XSTR_LBL_UPDATE_NEWVERSION'>Do you want to upgrade to the new version?</span>"
    					   + "</div>";
    			break;
            case TALKINGCANNOTUPDATE:
                contentTxt = "<div style='width:100%; text-align:center;'>"
                           + "<span id='XSTR_LBL_UPDATE_TALKING'>Have active call, Please update later!</span>"
                           + "</div>";
                break;
            case CLIENT_CERT:
		    	contentTxt = "<div style='width:100%; text-align:center;'>"
					   + "	<span id='XSTR_LBL_UPDATE_CLIENT_ERROR_HEAD'>The selected file is </span>"+ filename +"<span id='XSTR_LBL_UPDATE_CLIENT_ERROR_TAIL'> Certificate,Please choose other file and try again!</span>"
					   + "</div>";
                break;
            case AUTO_PROVISION:
    			contentTxt = "<div style='width:100%; text-align:center;'>"
    					   + "	<span id='XSTR_LBL_AUTOPRIVISION_NOW'>Do you want to auto provision now?</span>"
    					   + "</div>";
    			break;
			case INPUTIP:
			contentTxt = "<div style='width:100%; text-align:center;'>"
					   + "	<span id='XSTR_LBL_INPUT_IP'>Please input ip.</span>"
					   + "</div>";
			break;
	}
	
	content.style.width      = (dialogWidth  - 20) + "px";
	content.style.height 	 = (dialogHeight - 90) + "px";
	content.style.marginLeft = "10px";
	content.style.marginTop  = "10px";
	content.innerHTML 		 = contentTxt;
	content.setAttribute("class","box_con");
	
	return content;
}

function hiddenDialog() {
	document.body.removeChild(document.getElementById("dFrame"));
	document.body.removeChild(document.getElementById("dBg"));
	ShowFrame();
}

function getGrpsStr() {
	var grpArr = getPHBGroups().split(",");
	var gIdArr = getPHBGrpIds().split(",");
	var strs   = "";
	
	for (var i=0; i<grpArr.length; i++) {  
		if (grpArr[i]) {
			strs += "<div style='background-color:#d3d3d3;'>"
				 + "	<div style='margin-left:1px; margin-right:1px; background-color:white; text-align:left;'>"
				 + "		<input type='checkbox' name='grpboxs' value='" + grpArr[i] + "' class='"+gIdArr[i]+"'/>"
				 + "		<label>" + grpArr[i] + "</label>"
				 + "	</div>"
				 + "</div>";
		}
	}  
	return strs;
}
//=====================end of dialog build========================

//=====================keyboard event=============================
function keyUpEvent() {
	if (13 == event.keyCode) {	/* Key: Enter */
		switch (gFlag) {
			case WEBDIAL:
				webcall();
				break;
			case REBOOT:
				document.getElementById("DefaultReboot").click();
				break;
			case RESET:
				document.getElementById("DefaultReset").click();
				break;
			case CLEARCONF:
				document.getElementById("DefaultClear").click();
				break;
			case CTCDIALOG:
				addNewContacts();
				break;
			case ADDBLACKLIST:
				AddToBlackList();
                break;
            case ADDCALLBARRING:
          	    AddToCallBarring();
          	    break;
			case ADDGROUP:
				AddNewGroup();
				break;
			case ADDWHITELIST:
				AddToWhiteList();
				break;	
			case CLEARSELCONF:
				document.getElementById("DefaultSelsetClear").click();
				break;	
			case ADDDOORPHONELIST:
				AddToDoorphoneList();
				break;	
			case UPGRADE:
				document.getElementById("WebUpdate").click();
				break;						
			}
		ShowFrame();
	} else if (27 == event.keyCode) {	/* Key: ESC */
		hiddenDialog();
	} else if (38 == event.keyCode) {	/* Key: Up */
		if (WEBDIAL == gFlag) lineChange(-2);
	} else if (40 == event.keyCode) { 	/*  Key: Down */
		if (WEBDIAL == gFlag) lineChange(0);
	}
}

function lineChange(num) {
	var objs = document.getElementsByName("lineGrp");
	var len  = objs.length;
	var next = 0;
	
	for (var i=0; i<len; i++) {
		if (objs[i].checked) {
			if ((num == 0 && i == len-1) || (num < 0 && i == 0)) next = i;
			else 												 next = parseInt(objs[i].value) + num;
			continue;
		}
	}
	for (var j=0; j<len; j++) {
		objs[j].checked = false;
		if (j == next) objs[j].checked = true;
	}
}
//=====================end of keyboard event======================

function clickListener() {
	switch (gFlag) {
		case WEBDIAL:
			webcall();
			break;
		case REBOOT:
			document.getElementById("DefaultReboot").click();
			break;
		case RESET:
			document.getElementById("DefaultReset").click();
			break;
		case CLEARCONF:
			document.getElementById("DefaultClear").click();
			break;
		case CTCDIALOG:
			addNewContacts();
			break;
		case ADDBLACKLIST:
			AddToBlackList();
            break;
        case ADDCALLBARRING:
            AddToCallBarring();
            break;
        case ADDGROUP:
			AddNewGroup();
			break;
		case ADDWHITELIST:
			AddToWhiteList();
			break;
		case CLEARSELCONF:
			document.getElementById("DefaultSelsetClear").click();
			break;	
		case ADDDOORPHONELIST:
			AddToDoorphoneList();
			break;		
		case CONTACTSADDWHITELIST:
			ContactsAddWhiteList();
			break;
		case CALLLOGADDWHITELIST:
			CalllogAddWhiteList();
			break;	
		case WARN:
		case SECURITY:
		case RINGUPGRADE:case PICTUREUPGRADE:case SIZEERROR:case DSSICONUPGRADE:
		case FILELARGE:case NOTENOUGHSPACE:
		case TALKINGCANNOTUPDATE:
		case CLIENT_CERT:case FILELARGE:
			hiddenDialog();
			break;
        case AUTO_PROVISION:
            autoProvisionNow();
            break;
        case CLOUDPBOOKADDWHITELIST:
        	CloudPbookAddWhiteList();
        	break;
        case DELECTSOFTKEYPAGE:
            DeleteFunkeyPage();
            break;
        case VERIFY:
            ipCameraVerify();
            break;
        case SELECTDSSKEY:
            setDsskey();
            break;
		case UPGRADE:
			document.getElementById("WebUpdate").click();
			break;
			}


	ShowFrame();
}

function AddRestricteOutgoingCall()
{
	var form = document.createElement("form");
	form.method = "post";
	form.action = "";
	document.body.appendChild(form);
	
	var inp_Name = document.createElement("input");
	var number = document.getElementById("outgoing_number").value; 
	if(document.getElementById("outgoing_type").value == 1)
		number += ".";
	inp_Name.type = "hidden";
	inp_Name.name = "CSE_LimitPhone";
	inp_Name.value = number;
	form.appendChild(inp_Name);
	
	var inp_page = document.createElement("input");
	inp_page.type = "hidden";
	inp_page.name = "ReturnPage";
	inp_page.value = location.pathname.replace(/(.+)[\\/]/,"");
	form.appendChild(inp_page);
	
	var inp_Submit = document.createElement("input");
	inp_Submit.type = "submit";
	inp_Submit.name = "DefaultAdd";
	inp_Submit.value = "Add";
	inp_Submit.style.opacity="0.1";
	form.appendChild(inp_Submit);
	
	inp_Submit.click();
}

function AddNewGroup()
{
	var form = document.createElement("form");
	form.method = "post";
	form.action = "";
	document.body.appendChild(form);
	
	var inp_Name = document.createElement("input");
	inp_Name.type = "hidden";
	inp_Name.name = "PHB_NewGroupName";
	inp_Name.value = document.getElementById("addGroup_Name").value;
	form.appendChild(inp_Name);
	
	var inp_page = document.createElement("input");
	inp_page.type = "hidden";
	inp_page.name = "ReturnPage";
	inp_page.value = location.pathname.replace(/(.+)[\\/]/,"");
	form.appendChild(inp_page);
	
	var inp_Ring = document.createElement("input");
	inp_Ring.type = "hidden";
	inp_Ring.name = "PHB_NewGroupRing";
	inp_Ring.value = document.getElementById("addGroup_Ring").value;
	form.appendChild(inp_Ring);
	
	var inp_Submit = document.createElement("input");
	inp_Submit.type = "submit";
	if(getPHBIsModify())
	{
		var inp_idx = document.createElement("input");
		inp_idx.type = "hidden";
		inp_idx.name = "G_Id";
		inp_idx.value = getPHBIdx();
		form.appendChild(inp_idx);
	
		inp_Submit.name = "DefaultModify";
		inp_Submit.style.opacity="0.1";
		inp_Submit.value = "Modify";
	}
	else 
	{
		inp_Submit.name = "DefaultAdd";
		inp_Submit.value = "Add";
		inp_Submit.style.opacity="0.1";
	}
	form.appendChild(inp_Submit);
	
	inp_Submit.click();
}

function AddToBlackList()
{
	var form = document.createElement("form");
	form.method = "post";
	form.action = "";
	document.body.appendChild(form);
	
	var inp_Num = document.createElement("input");
	inp_Num.type = "hidden";
	inp_Num.name = "CSE_BlackPhone";
	inp_Num.value = document.getElementById("addBlackList_Num").value;
	form.appendChild(inp_Num);
	
	var inp_Line = document.createElement("input");
	inp_Line.type = "hidden";
	inp_Line.name = "CSE_BlackPhoneLine_RW";
	inp_Line.value = document.getElementById("addBlackList_Line").value;
	form.appendChild(inp_Line);

    var inp_Prefix = document.createElement("input");
    inp_Prefix.type = "hidden";
    inp_Prefix.name = "CSE_BlackPhonePrefix_RW";
    inp_Prefix.value = document.getElementById("addBlackPhonePrefix").value;
    form.appendChild(inp_Prefix);
	
	var inp_page = document.createElement("input");
	inp_page.type = "hidden";
	inp_page.name = "ReturnPage";
	inp_page.value = location.pathname.replace(/(.+)[\\/]/,"");
	form.appendChild(inp_page);
	
	var inp_Submit = document.createElement("input");
	inp_Submit.type = "submit";
	inp_Submit.name = "DefaultAdd";
	inp_Submit.value = "Add";
	inp_Submit.style.opacity="0.1";
	form.appendChild(inp_Submit);
	
	inp_Submit.click();
}

function AddToCallBarring()
{
	var form = document.createElement("form");
	form.method = "post";
	form.action = "";
	document.body.appendChild(form);
	
	var inp_Num = document.createElement("input");
	inp_Num.type = "hidden";
	inp_Num.name = "CSE_RestrictOut";
	inp_Num.value = document.getElementById("addRestrictOut_Num").value;
	form.appendChild(inp_Num);
	
	var inp_Line = document.createElement("input");
	inp_Line.type = "hidden";
	inp_Line.name = "CSE_RestrictOutLine_RW";
	inp_Line.value = document.getElementById("addRestrictOut_Line").value;
	form.appendChild(inp_Line);

    var inp_Prefix = document.createElement("input");
    inp_Prefix.type = "hidden";
    inp_Prefix.name = "CSE_RestrictOutPrefix_RW";
    inp_Prefix.value = document.getElementById("addRestrictOutPrefix").value;
    form.appendChild(inp_Prefix);

	var inp_page = document.createElement("input");
	inp_page.type = "hidden";
	inp_page.name = "ReturnPage";
	inp_page.value = location.pathname.replace(/(.+)[\\/]/,"");
	form.appendChild(inp_page);
	
	var inp_Submit = document.createElement("input");
	inp_Submit.type = "submit";
	inp_Submit.name = "DefaultAdd";
	inp_Submit.value = "Add";
	inp_Submit.style.opacity="0.1";
	form.appendChild(inp_Submit);
	
	inp_Submit.click();
}

function AddToWhiteList()
{
	var form = document.createElement("form");
	form.method = "post";
	form.action = "";
	document.body.appendChild(form);
	
	var inp_Num = document.createElement("input");
	inp_Num.type = "hidden";
	inp_Num.name = "CSE_WhitePhone";
	inp_Num.value = document.getElementById("addWhiteList_Num").value;
	form.appendChild(inp_Num);
	
	var inp_Line = document.createElement("input");
	inp_Line.type = "hidden";
	inp_Line.name = "CSE_WhitePhoneLine_RW";
	inp_Line.value = document.getElementById("addWhiteList_Line").value;
	form.appendChild(inp_Line);

	var inp_Type = document.createElement("input");
	inp_Type.type = "hidden";
	inp_Type.name = "CSE_WhitePhoneType_RW";
	inp_Type.value = document.getElementById("addWhiteList_Type").value;
	form.appendChild(inp_Type);

    var inp_Prefix = document.createElement("input");
    inp_Prefix.type = "hidden";
    inp_Prefix.name = "CSE_WhitePhonePrefix_RW";
    inp_Prefix.value = document.getElementById("addWhiteListPrefix").value;
    form.appendChild(inp_Prefix);
	
	var inp_page = document.createElement("input");
	inp_page.type = "hidden";
	inp_page.name = "ReturnPage";
	inp_page.value = location.pathname.replace(/(.+)[\\/]/,"");
	form.appendChild(inp_page);
	
	var inp_Submit = document.createElement("input");
	inp_Submit.type = "submit";
	inp_Submit.name = "DefaultAdd";
	inp_Submit.value = "Add";
	inp_Submit.style.opacity="0.1";
	form.appendChild(inp_Submit);
	
	inp_Submit.click();
}

function ContactsAddWhiteList()
{
	var form = document.createElement("form");
	form.method = "post";
	form.action = "";
	document.body.appendChild(form);
	
	var inp_Index = document.createElement("input");
	inp_Index.type = "hidden";
	inp_Index.name = "PHB_SelectCheckBox_Sets";
	inp_Index.value = getCheckId('pbk_chkboxs');
	form.appendChild(inp_Index);
	
	var inp_Type = document.createElement("input");
	inp_Type.type = "hidden";
	inp_Type.name = "CSE_WhitePhoneType_RW";
	inp_Type.value = document.getElementById("addWhiteList_Type").value;
	form.appendChild(inp_Type);
	
	var inp_Submit = document.createElement("input");
	inp_Submit.type = "submit";
	inp_Submit.name = "DefaultAddWhite";
	inp_Submit.value = "Add to Whitelist";
	inp_Submit.style.opacity="0.1";
	form.appendChild(inp_Submit);
	
	inp_Submit.click();
}

function autoProvisionNow()
{
    var form = document.createElement("form");
	form.method = "post";
	form.action = "";
	document.body.appendChild(form);
		
	var inp_Submit = document.createElement("input");
	inp_Submit.type = "submit";
	inp_Submit.name = "autoProvisionNow";
	inp_Submit.value = "autopNow";
	inp_Submit.style.opacity="0.1";
	form.appendChild(inp_Submit);
	
	inp_Submit.click();
}

function CalllogAddWhiteList()
{
	var form = document.createElement("form");
	form.method = "post";
	form.action = "";
	document.body.appendChild(form);
	
	var inp_Index = document.createElement("input");
	inp_Index.type = "hidden";
	inp_Index.name = "CUS_SelectCheckBox_Sets";
	inp_Index.value = getCheckId('clog_chkboxs');
	form.appendChild(inp_Index);
	
	var inp_Type = document.createElement("input");
	inp_Type.type = "hidden";
	inp_Type.name = "CSE_WhitePhoneType_RW";
	inp_Type.value = document.getElementById("addWhiteList_Type").value;
	form.appendChild(inp_Type);
	
	var inp_Submit = document.createElement("input");
	inp_Submit.type = "submit";
	inp_Submit.name = "DefaultAddWhite";
	inp_Submit.value = "Add to Whitelist";
	inp_Submit.style.opacity="0.1";
	form.appendChild(inp_Submit);
	
	inp_Submit.click();
}

function addNewContacts()
{
	var name = document.getElementById("addContact_Name").value;
	var tel1 = document.getElementById("addContact_Tel1").value;
	var tel2 = document.getElementById("addContact_Tel2").value;
	var tel3 = document.getElementById("addContact_Tel3").value;
	var line = document.getElementById("addContact_Line").value;
	var ring = document.getElementById("addContact_Ring").options[document.getElementById("addContact_Ring").options.selectedIndex].value;
	var grps = "";
	var boxs = document.getElementsByName("grpboxs");
	var len = boxs.length;
	
	for(var i=0; i<len; i++)
	{
		if(boxs[i].checked)
		{
			if(grps.length > 0)	grps += ",";
			grps += boxs[i].className;
		}
	}
	
	var form = document.createElement("form");
	form.method = "post";
	form.action = "";
	document.body.appendChild(form);
	
	var inp_Name = document.createElement("input");
	inp_Name.type = "hidden";
	inp_Name.name = "PHB_Name";
	inp_Name.value = name;
	form.appendChild(inp_Name);
	
	var inp_Num = document.createElement("input");
	inp_Num.type = "hidden";
	inp_Num.name = "PHB_Num";
	inp_Num.value = tel1;
	form.appendChild(inp_Num);
	
	var inp_Mob = document.createElement("input");
	inp_Mob.type = "hidden";
	inp_Mob.name = "PHB_Mobile";
	inp_Mob.value = tel2;
	form.appendChild(inp_Mob);
	
	var inp_Oth = document.createElement("input");
	inp_Oth.type = "hidden";
	inp_Oth.name = "PHB_Other";
	inp_Oth.value = tel3;
	form.appendChild(inp_Oth);
	
	var inp_Ling = document.createElement("input");
	inp_Ling.type = "hidden";
	inp_Ling.name = "PHB_Line_RW";
	inp_Ling.value = line;
	form.appendChild(inp_Ling);
	
	var inp_Ring = document.createElement("input");
	inp_Ring.type = "hidden";
	inp_Ring.name = "PHB_Ring_RW";
	inp_Ring.value = ring;
	form.appendChild(inp_Ring);
	
	var inp_Grp = document.createElement("input");
	inp_Grp.type = "hidden";
	inp_Grp.name = "PHB_SelectGroup_Sets";
	inp_Grp.value = grps;
	form.appendChild(inp_Grp);
	
	var inp_page = document.createElement("input");
	inp_page.type = "hidden";
	inp_page.name = "ReturnPage";
	inp_page.value = location.pathname.replace(/(.+)[\\/]/,"");
	form.appendChild(inp_page);
	
	var inp_submit = document.createElement("input");
	inp_submit.type = "submit";
	if(getPHBIsModify())
	{
		var inp_idx = document.createElement("input");
		inp_idx.type = "hidden";
		inp_idx.name = "PHB_Id";
		inp_idx.value = getPHBIdx();
		form.appendChild(inp_idx);
	
		inp_submit.name = "DefaultModify";
		inp_submit.style.opacity="0.1";
		inp_submit.value = "Modify";
	}
	else 
	{
		inp_submit.name = "DefaultAdd";
		inp_submit.value = "Add";
		inp_submit.style.opacity="0.1";
	}
	form.appendChild(inp_submit);
	inp_submit.click();
}

function webcall()
{
	var form = document.createElement("form");
	form.method = "post";
	form.action = "";
	document.body.appendChild(form);
	
	var inp_num = document.createElement("input");
	inp_num.type = "hidden";
	inp_num.name = "PHB_AutoDialNumber";
	inp_num.value = document.getElementById("num").value;
	form.appendChild(inp_num);
	
	var inp_page = document.createElement("input");
	inp_page.type = "hidden";
	inp_page.name = "ReturnPage";
	inp_page.value = location.pathname.replace(/(.+)[\\/]/,"");
	form.appendChild(inp_page);
	
	var inp_submit = document.createElement("input");
	inp_submit.type = "submit";
	inp_submit.name = "AutoDialSubmit";
	inp_submit.value = "submit";
	inp_submit.style.opacity="0.1";
	form.appendChild(inp_submit);
	
	var inp_line = document.createElement("input");
	var line = "1";
	inp_line.type = "hidden";
	inp_line.name = "PHB_AutoDialLine";
	var objs = document.getElementsByName("lineGrp");
	var len = objs.length;
	for(var i=0; i<len; i++){
		if(objs[i].checked)
		{
			line = objs[i].value;
			continue;
		}
	}
	inp_line.value = line;
	form.appendChild(inp_line);
	ShowFrame();
	inp_submit.click();
}

function AddToDoorphoneList()
{

	var form = document.createElement("form");
	form.method = "post";
	form.action = "";
	document.body.appendChild(form);
	
	var inp_Num = document.createElement("input");
	inp_Num.type = "hidden";
	inp_Num.name = "CSE_DoorphoneList_Name";
	inp_Num.value = document.getElementById("addDoorphoneList_Name").value;
	form.appendChild(inp_Num);

	var inp_Num = document.createElement("input");
	inp_Num.type = "hidden";
	inp_Num.name = "CSE_DoorphoneList_Num";
	inp_Num.value = document.getElementById("addDoorphoneList_Num").value;
	form.appendChild(inp_Num);	
	
	var inp_Line = document.createElement("input");
	inp_Line.type = "hidden";
	inp_Line.name = "CSE_DoorphoneList_Line_RW";
	inp_Line.value = document.getElementById("addDoorphoneList_Line").value;
	form.appendChild(inp_Line);

	var inp_Num = document.createElement("input");
	inp_Num.type = "hidden";
	inp_Num.name = "CSE_DoorphoneList_AccessCodec";
	inp_Num.value = ENCODE_BASE64_PREFIX + base64encode(document.getElementById("addDoorphoneList_AccessCodec").value);
	form.appendChild(inp_Num);
	
	var inp_Num = document.createElement("input");
	inp_Num.type = "hidden";
	inp_Num.name = "CSE_DoorphoneList_Password";
	inp_Num.value = ENCODE_BASE64_PREFIX + base64encode(document.getElementById("addDoorphoneList_Password").value);
	form.appendChild(inp_Num);
	
	var inp_page = document.createElement("input");
	inp_page.type = "hidden";
	inp_page.name = "ReturnPage";
	inp_page.value = location.pathname.replace(/(.+)[\\/]/,"");
	form.appendChild(inp_page);
	
	var inp_Submit = document.createElement("input");
	inp_Submit.type = "submit";
	
	if(getCSEIsModify())
	{
		var inp_idx = document.createElement("input");
		inp_idx.type = "hidden";
		inp_idx.name = "CSE_Id";
		inp_idx.value = getCSEIdx();
		form.appendChild(inp_idx);
	
		inp_Submit.name = "DefaultModify";
		inp_Submit.style.opacity="0.1";
		inp_Submit.value = "Modify";
	} else {
	    inp_Submit.name = "DefaultAdd";
	    inp_Submit.value = "Add";
		inp_Submit.style.opacity="0.1";
	}
	form.appendChild(inp_Submit);
	
	inp_Submit.click();
}

function CloudPbookAddWhiteList(){
    var addWhiteForm = document.getElementById("addWhiteForm");
    var addWhiteValue = document.getElementById("addWhiteValue");
    var selectType = document.getElementById("addWhiteList_Type");
    var addWhiteType = document.getElementById("addWhiteType");
    var addWhiteName = document.getElementById("addWhiteName");
    var val = getCheckCloudPbook();

    var i=0;
    var len = val.length>=10?10:val.length;

    for (i=0; i<len; i++) 
    {
        addWhiteValue.value += val[i];
    }

    for (i=1; i<val.length/10; i++) 
    {
        var addTagInput = document.createElement("input");//创建标签
        addTagInput.type = "hidden";//设置类型
        addTagInput.name = "addWhiteValue" + "(" + i + ")";          
        addTagInput.value = val[i*10] + val[i*10+1] + val[i*10+2] + val[i*10+3] + val[i*10+4] + val[i*10+5] + val[i*10+6] + val[i*10+7] + val[i*10+8] + val[i*10+9];//设置值
        var addresult = addWhiteForm.appendChild(addTagInput);//添加标签
    }

    for (var j=0; j<val.length%10; j++) 
    {
        var addTagInput = document.createElement("input");
        addTagInput.type = "hidden";
        addTagInput.name = "addWhiteValue" + "(" + i + ")";          
        addTagInput.value += val[i*10+j];
        var addresult = addWhiteForm.appendChild(addTagInput);
    }

    addWhiteType.value = selectType.value;
    addWhiteName.value = pbookType + phoneBookNum;
    addWhiteForm.submit();
}

function DeleteFunkeyPage(){
	document.getElementById("deleteFunPage").click();
}

function ipCameraVerify(){
    var verifyForm = document.getElementById("verifyForm");
    var verifyUserNmae = document.getElementById("verifyUserNmae");
    var verifyPassword = document.getElementById("verifyPassword");
    var userNameVal = document.getElementById("dataUserName").value;
    var passwordVal = document.getElementById("dataPassword").value;

    verifyUserNmae.value = userNameVal;
    verifyPassword.value = passwordVal;
    verifyForm.submit();
}

function setDsskey(){
	var page = document.getElementById("dsskeyPage").value;
	var num = document.getElementById("dsskeyName").value;
    var name = document.getElementById("inputName").value;

    document.getElementById("postPage").value = page;
    document.getElementById("postNum").value = num;
    document.getElementById("postName").value = name;

	document.getElementById("setDsskey").submit();
}

//base64  ---------------------------------------------------------------------
var base64EncodeChars = "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+/";  
var base64DecodeChars = new Array(-1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, 62, -1, -1, -1, 63, 52, 53, 54, 55, 56, 57, 58, 59, 60, 61, -1, -1, -1, -1, -1, -1, -1, 0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15, 16, 17, 18, 19, 20, 21, 22, 23, 24, 25, -1, -1, -1, -1, -1, -1, 26, 27, 28, 29, 30, 31, 32, 33, 34, 35, 36, 37, 38, 39, 40, 41, 42, 43, 44, 45, 46, 47, 48, 49, 50, 51, -1, -1, -1, -1, -1);  
/** 
 * base64
 * @param {Object} str 
 */  
function base64encode(str){  
    var out, i, len;  
    var c1, c2, c3;  
    len = str.length;  
    i = 0;  
    out = "";  
    while (i < len) {  
        c1 = str.charCodeAt(i++) & 0xff;  
        if (i == len) {  
            out += base64EncodeChars.charAt(c1 >> 2);  
            out += base64EncodeChars.charAt((c1 & 0x3) << 4);  
            out += "==";  
            break;  
        }  
        c2 = str.charCodeAt(i++);  
        if (i == len) {  
            out += base64EncodeChars.charAt(c1 >> 2);  
            out += base64EncodeChars.charAt(((c1 & 0x3) << 4) | ((c2 & 0xF0) >> 4));  
            out += base64EncodeChars.charAt((c2 & 0xF) << 2);  
            out += "=";  
            break;  
        }  
        c3 = str.charCodeAt(i++);  
        out += base64EncodeChars.charAt(c1 >> 2);  
        out += base64EncodeChars.charAt(((c1 & 0x3) << 4) | ((c2 & 0xF0) >> 4));  
        out += base64EncodeChars.charAt(((c2 & 0xF) << 2) | ((c3 & 0xC0) >> 6));  
        out += base64EncodeChars.charAt(c3 & 0x3F);  
    }  
    return out;  
}  
/** 
 * base64
 * @param {Object} str 
 */  
function base64decode(str){  
    var c1, c2, c3, c4;  
    var i, len, out;  
    len = str.length;  
    i = 0;  
    out = "";  
    while (i < len) {  
        /* c1 */  
        do {  
            c1 = base64DecodeChars[str.charCodeAt(i++) & 0xff];  
        }  
        while (i < len && c1 == -1);  
        if (c1 == -1)   
            break;  
        /* c2 */  
        do {  
            c2 = base64DecodeChars[str.charCodeAt(i++) & 0xff];  
        }  
        while (i < len && c2 == -1);  
        if (c2 == -1)   
            break;  
        out += String.fromCharCode((c1 << 2) | ((c2 & 0x30) >> 4));  
        /* c3 */  
        do {  
            c3 = str.charCodeAt(i++) & 0xff;  
            if (c3 == 61)   
                return out;  
            c3 = base64DecodeChars[c3];  
        }  
        while (i < len && c3 == -1);  
        if (c3 == -1)   
            break;  
        out += String.fromCharCode(((c2 & 0XF) << 4) | ((c3 & 0x3C) >> 2));  
        /* c4 */  
        do {  
            c4 = str.charCodeAt(i++) & 0xff;  
            if (c4 == 61)   
                return out;  
            c4 = base64DecodeChars[c4];  
        }  
        while (i < len && c4 == -1);  
        if (c4 == -1)   
            break;  
        out += String.fromCharCode(((c3 & 0x03) << 6) | c4);  
    }  
    return out;  
}  
