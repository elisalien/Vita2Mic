#include "output.h"

#if defined(_WIN32)
AudioOutput *create_wasapi_output();
AudioOutput *create_audio_output() { return create_wasapi_output(); }
#elif defined(__APPLE__)
AudioOutput *create_coreaudio_output();
AudioOutput *create_audio_output() { return create_coreaudio_output(); }
#elif defined(V2M_HAVE_PIPEWIRE)
AudioOutput *create_pipewire_output();
AudioOutput *create_audio_output() { return create_pipewire_output(); }
#else
AudioOutput *create_null_output();
AudioOutput *create_audio_output() { return create_null_output(); }
#endif
