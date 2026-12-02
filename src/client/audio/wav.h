/* Load a sound file into an OpenAL buffer. See wav.c. */
#ifndef CL_AUDIO_WAV_H
#define CL_AUDIO_WAV_H

void __cdecl loadwav(int sound, const char *path, float reference);
void __cdecl createwav(int sound, float reference);
int wav_accepts(int frequency, unsigned format, unsigned channels, unsigned length);
int wav_format(unsigned format);

#endif /* CL_AUDIO_WAV_H */
