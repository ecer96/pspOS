	.set noreorder

#include "pspimport.s"

	IMPORT_START "sceMeCore_driver", 0x00010000
	IMPORT_FUNC "sceMeCore_driver", 0x3A2E60BB, sceMeBootStart620
	IMPORT_FUNC "sceMeCore_driver", 0x99E4DBFA, sceMeBootStart635
	IMPORT_FUNC "sceMeCore_driver", 0x5DFF5C50, sceMeBootStart660
