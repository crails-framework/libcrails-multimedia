#ifndef  CRAILS_MULTIMEDIA_FFMPEG_HPP
# define CRAILS_MULTIMEDIA_FFMPEG_HPP

# include <string>
# include <utility>
# include <vector>

// Internal to libcrails-multimedia
namespace Crails::Ffmpeg
{
  typedef std::pair<unsigned int, unsigned int> Dimensions;

  std::string run_ffmpeg(const std::vector<std::string>& arguments);
  std::string run_ffprobe(const std::vector<std::string>& arguments);
  void        convert(const std::string& source, const std::vector<std::string>& options, const std::string& temporary, const std::string& output);
  Dimensions  probe_dimensions(const std::string& path);
  Dimensions  scale_to(Dimensions, unsigned int size);
  std::string scale_filter(Dimensions);
}

#endif
