# libcrails-multimedia

C++ library


## Video renditions

```cpp
Crails::VideoFile video;

video.use_uploaded_file(params["video"]);
if (video.prepare_renditions()) // removes metadata, writes the poster, changes the uid
  video.generate_renditions();  // takes minutes: run it in a thread or a task
```

Save the uid after `prepare_renditions`. Names then look like this, and are all that
is needed to render the page:

    1735560000_aB3xZ~1920x1080~240-360-480-720-1080~mp4.mov
    1735560000_aB3xZ~1920x1080~240-360-480-720-1080~mp4~v720.mp4
    1735560000_aB3xZ~1920x1080~240-360-480-720-1080~mp4~poster.webp

Renditions are progressive files. A size is the shortest side of the video, and
videos are never upscaled. Each file appears once complete: `get_renditions()` lists
what is planned, so list `get_url()` as the last `<source>` of a `<video>`.
`generate_renditions` skips existing files, so it can safely run again.

Sizes and formats are arguments of `prepare_renditions`. Formats are `mp4` (H.264,
the default), `webm` (VP9) and `hevc` (H.265); use `get_rendition_mimetype` for the
`type` attribute. To change encoding settings, override `get_encoding_options`.

Requires `ffmpeg` and `ffprobe` in `/usr/bin`, with libx264, libwebp, and libvpx or
libx265 for the optional formats.
