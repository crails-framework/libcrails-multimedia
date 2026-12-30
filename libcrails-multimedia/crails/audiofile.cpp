#include "audiofile.hpp"
#include "multimedia/ffmpeg.hpp"
#include "multimedia/convert_failure.hpp"
#include <filesystem>

using namespace std;
using namespace Crails;

AudioFile AudioFile::as_format(Format format) const
{
  AudioFile copy(*this);

  switch (format)
  {
  case Mp3Format:
    copy.convert(get_store_path(), "mp3", "audio/mpeg", "libmp3lame");
    break ;
  case WebmFormat:
    copy.convert(get_store_path(), "weba", "audio/webm", "libopus");
    break ;
  case OggFormat:
    copy.convert(get_store_path(), "oga", "audio/ogg", "libvorbis");
    break ;
  }
  return copy;
}

void AudioFile::convert(const string& directory, const string& extension, const string& mimetype, const string& codec)
{
  // The copy does not know of the store path its source may have overridden
  const string source = directory + '/' + get_filename();

  this->extension = extension;
  this->mimetype = mimetype;
  this->operator=(this->name + '.' + this->mimetype + '.' + this->extension);

  const string output = directory + '/' + get_filename();

  if (!filesystem::exists(source))
    throw MultimediaConvertFailure("source file does not exist: " + source);
  if (source == output)
    return ; // already in this format
  Ffmpeg::convert(source, {"-acodec", codec}, directory + '/' + name + separator + "tmp." + extension, output);
}
