#include "cdprot.h"

extern int tracklen_CheckTrackLengths(void);

int CD_Overburn_Verify(void)
{
	return tracklen_CheckTrackLengths();
}
