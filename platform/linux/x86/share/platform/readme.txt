Steps of using platform to build a new product:

1. Customized configuration files as you need:
cfg: 
	default_sys_config.txt:  
	    You must set each value in module "<PROP CONFIG MODULE>"with care. You can customize each configuration items in this file.
	default_user_config.txt: 
	    Running configuration, it is not necessary when initialize.
fs: 
	1.mmiset 
	    It is web pages of all platform functions. You can customize the web pages by untar this file.
	
keymap:
    keymaps.txt  
	    Refer this file to map the real key code to platform key code.
    syskeys.txt  
	    Used by Android, define system key which should not be processed by platform.
	
2. Refer main.c to create your own main() entry, keep the relative order of each module initializing as the reference code .
  (1) Implement your storage device module "sdev", if you don't use standard file system.
  (2) Use real DSP code to replace mmDummyDevInit.
  (3) CA module is an alternative module, default key process, you can use as need.
  (4) DSSKEY module is an alternative module.
  (5) Leave user_syskill() unmodified, which needs by vcore.
  (6) If you use NM module of platform, you must implement functions in networkDevice.h, networkSevices.h, networkUtils.h, 
      else you need to implement functions in nmApi.h which need by vcore.
  