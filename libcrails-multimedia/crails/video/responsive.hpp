#ifndef  CRAILS_VIDEO_RESPONSIVE_HPP
# define CRAILS_VIDEO_RESPONSIVE_HPP

# include <crails/videofile.hpp>
# include <vector>

namespace Crails::Video
{
  class Responsive : public Basic
  {
  public:
    struct Rendition
    {
      unsigned int size, width, height; // size is the shortest side: the "720" of 720p
      std::string  format;
    };

    // Sizes larger than the video are ignored: videos are never upscaled
    static const std::vector<unsigned int> default_rendition_sizes;
    // "mp4" (H.264 and AAC), "webm" (VP9 and Opus) or "hevc" (H.265 and AAC)
    static const std::vector<std::string> default_rendition_formats;

    static std::string get_rendition_mimetype(const std::string& format);

    Responsive() {}
    Responsive(const std::string& uid) : Basic(uid) {}

    // Removes the metadata of the file, generates its poster, and writes in its name
    // what renditions it will have. This changes the uid. Returns false, without
    // throwing, when the file is not a video.
    bool prepare_renditions(const std::vector<unsigned int>& sizes = default_rendition_sizes,
                            const std::vector<std::string>& formats = default_rendition_formats);
    // Encodes the missing renditions: this takes minutes. Safe to run again.
    void generate_renditions();

    // These only read the name of the file
    std::pair<unsigned int, unsigned int> get_dimensions() const;
    // In the order browsers should consider them: mp4 last, largest first
    std::vector<Rendition> get_renditions() const;
    std::string get_rendition_filepath(const Rendition&) const;
    std::string get_rendition_url(const Rendition&) const;

  protected:
    virtual std::vector<std::string> get_encoding_options(const std::string& format) const;
  };
}

#endif
