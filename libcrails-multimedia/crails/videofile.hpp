#ifndef  CRAILS_VIDEOFILE_HPP
# define CRAILS_VIDEOFILE_HPP

# include <crails/attachment.hpp>
# include <utility>

namespace Crails
{
  namespace Video
  {
    class Basic : public Attachment
    {
    public:
      enum Format
      {
        OggFormat,
        WebmFormat,
        Mp4Format
      };

      Basic() {}
      Basic(const std::string& uid) : Attachment(uid) {}

      Basic as_format(Format);
      std::pair<unsigned int, unsigned int> size() const; // {0, 0} if not a video

      // Rewrites the file without its metadata (where it was filmed, among others).
      // Returns false if it is not a video.
      bool strip_metadata() const;
      // From the frame at one second. `shortest_side` defaults to the video's own.
      void generate_poster(unsigned int shortest_side = 0) const;
      std::string get_poster_filepath() const;
      std::string get_poster_url() const;

    private:
      void convert(const std::string& directory, const std::string& extension, const std::string& mimetype, const std::string& video_codec, const std::string& audio_codec);
    };
  }

  typedef Video::Basic VideoFile;
}

#endif
