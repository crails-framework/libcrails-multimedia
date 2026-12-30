#include "videofile.hpp"
#include "multimedia/ffmpeg.hpp"
#include "multimedia/convert_failure.hpp"
#include <algorithm>
#include <filesystem>

using namespace std;
using namespace Crails;
using namespace Crails::Video;

pair<unsigned int, unsigned int> Basic::size() const
{
  try
  {
    return Ffmpeg::probe_dimensions(get_filepath());
  }
  catch (const MultimediaConvertFailure&)
  {
    return {0, 0};
  }
}

// Copies the video and audio streams as they are: location and device information,
// as well as data tracks, are left behind. The rotation is kept.
bool Basic::strip_metadata() const
{
  if (!size().first)
    return false;
  Ffmpeg::convert(
    get_filepath(),
    {"-map", "0:V:0", "-map", "0:a?", "-c", "copy", "-map_metadata", "-1", "-map_chapters", "-1"},
    get_derived_filepath("tmp." + extension),
    get_filepath()
  );
  return true;
}

void Basic::generate_poster(unsigned int shortest_side) const
{
  const auto dimensions = size();

  if (!dimensions.first)
    throw MultimediaConvertFailure("not a video: " + get_filepath());

  const string temporary = get_derived_filepath("tmp.webp");
  const string scale = Ffmpeg::scale_filter(Ffmpeg::scale_to(
    dimensions, shortest_side ? shortest_side : min(dimensions.first, dimensions.second)
  ));

  try
  {
    // The first frame is often black: look one second further
    Ffmpeg::convert(get_filepath(), {"-ss", "1", "-frames:v", "1", "-vf", scale}, temporary, get_poster_filepath());
  }
  catch (const exception&)
  {
    // Shorter than a second
    Ffmpeg::convert(get_filepath(), {"-frames:v", "1", "-vf", scale}, temporary, get_poster_filepath());
  }
}

string Basic::get_poster_filepath() const
{
  return get_derived_filepath("poster.webp");
}

string Basic::get_poster_url() const
{
  return get_derived_url("poster.webp");
}

Video::Basic Basic::as_format(Format format)
{
  Basic copy(*this);

  switch (format)
  {
  case Mp4Format:
    copy.convert(get_store_path(), "mp4", "video/mp4", "libx264", "aac");
    break ;
  case WebmFormat:
    copy.convert(get_store_path(), "webm", "video/webm", "libvpx-vp9", "libopus");
    break ;
  case OggFormat:
    copy.convert(get_store_path(), "ogv", "video/ogg", "libtheora", "libvorbis");
    break ;
  }
  return copy;
}

void Basic::convert(const string& directory, const string& extension, const string& mimetype, const string& vcodec, const string& acodec)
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
  Ffmpeg::convert(source, {"-c:v", vcodec, "-c:a", acodec}, directory + '/' + name + separator + "tmp." + extension, output);
}
