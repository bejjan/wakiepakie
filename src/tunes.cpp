// Built-in alarm tunes, as RTTTL (see rtttl.h). All are either written for
// this project or long in the public domain. The first one is the default.
#include "rtttl.h"

const char *const BUILTIN_TUNES[] = {
    // Original
    "Wake up:d=8,o=6,b=150:d,f#,a,f#,d,a5,4d,e,g,b,g,2a,b,a,g,f#,e,f#,g,a,f#,e,d,e,4d,p,d,f#,a,4d7.",
    // Original
    "Sunny hop:d=8,o=6,b=160:d,p,f#,p,a,p,f#,a,4b,a,p,4f#,p,e,p,g,p,b,p,g,b,4c#7,b,p,4g,p,a,a,b,a,f#,d,e,f#,4d,p,4d7",
    // Grieg, Peer Gynt: Morning Mood (opening theme)
    "Morning (Grieg):d=8,o=6,b=110:4b,g#,f#,e,f#,4g#.,4b,g#,f#,e,f#,g#,f#,g#,4b,g#,4b,c#7,4g#,c#7,4b,g#,f#,2e.",
    // Beethoven, Symphony No. 9: Ode to Joy
    "Ode to Joy:d=4,o=6,b=140:f#,f#,g,a,a,g,f#,e,d,d,e,f#,f#.,8e,2e,f#,f#,g,a,a,g,f#,e,d,d,e,f#,e.,8d,2d",
    // Mozart: Eine kleine Nachtmusik (opening)
    "Little Night Music:d=8,o=6,b=130:4g,p,d,4g,p,d,g,d,g,b,4d7,4p,4c7,p,a,4c7,p,a,c7,a,f#,a,4d,4p",
    // Traditional
    "Frere Jacques:d=4,o=6,b=120:d,e,f#,d,d,e,f#,d,f#,g,2a,f#,g,2a,8a,8b,8a,8g,f#,d,8a,8b,8a,8g,f#,d,d,a5,2d,d,a5,2d",
    // Traditional
    "Twinkle Twinkle:d=4,o=6,b=120:d,d,a,a,b,b,2a,g,g,f#,f#,e,e,2d,a,a,g,g,f#,f#,2e,a,a,g,g,f#,f#,2e,d,d,a,a,b,b,2a,g,g,f#,f#,e,e,2d",
};
const int BUILTIN_TUNE_COUNT = sizeof(BUILTIN_TUNES) / sizeof(BUILTIN_TUNES[0]);
