function xCookie() {
	this.setCookie = function(name, val, exdays) {
		var exdate = new Date();
		exdate.setDate(exdate.getDate() + exdays);
		document.cookie = name + "=" + escape(val)
			+ (exdays == null ? "" : ";expires=" + exdate.toGMTString());
	}
	
	this.getCookie = function(name) {
		if (document.cookie.length > 0) {
			var startPos = document.cookie.indexOf(name + "=");
			var endPos = -1;
			if (startPos > -1) {
				startPos += name.length + 1;
				endPos = document.cookie.indexOf(";", startPos);
				if (endPos == -1) endPos = document.cookie.length;
				return unescape(document.cookie.substring(startPos, endPos));
			}
		}
		return "";
	}
}