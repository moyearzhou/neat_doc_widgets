#ifndef ZOTPAPER_PDF_SYSTEM_FONTS_H_
#define ZOTPAPER_PDF_SYSTEM_FONTS_H_

#include <string>
#include <utility>
#include <vector>

#include "fpdf_sysfontinfo.h"

// PDFium is process-wide. Create and destroy the single instance under the
// renderer mutex, before opening the first document and after closing the last.
class PdfiumLibrary {
 public:
  explicit PdfiumLibrary(std::vector<std::string> directories)
      : directories_(std::move(directories)) {
    // The Linux PDFium build otherwise searches /usr/share/fonts. It borrows
    // the null-terminated list, including its strings, for lazy enumeration.
    for (const auto& dir : directories_) paths_.push_back(dir.c_str());
    paths_.push_back(nullptr);
    FPDF_LIBRARY_CONFIG config{};
    config.version = 2;
    config.m_pUserFontPaths = paths_.data();
    FPDF_InitLibraryWithConfig(&config);

    fonts_ = FPDF_GetDefaultSystemFontInfo();
    if (fonts_) {
      // Keep the original object: PDFium's callbacks use private data beyond
      // the public struct to enumerate faces and read TTF/TTC font tables.
      defaultMap_ = fonts_->MapFont;
      fonts_->MapFont = MapFont;
      FPDF_SetSystemFontInfo(fonts_);
    }
  }

  ~PdfiumLibrary() {
    // PDFium calls Release during teardown; the interface itself is ours.
    FPDF_DestroyLibrary();
    if (fonts_) FPDF_FreeDefaultSystemFontInfo(fonts_);
    defaultMap_ = nullptr;
  }

  PdfiumLibrary(const PdfiumLibrary&) = delete;
  PdfiumLibrary& operator=(const PdfiumLibrary&) = delete;

 private:
  static void* MapFont(FPDF_SYSFONTINFO* info, int weight, FPDF_BOOL italic,
                       int charset, int pitch, const char* face, FPDF_BOOL* exact) {
    // GBK-EUC-H PDFs often refer to unembedded FangZheng fonts. Even the
    // digit-only HarmonyOS Sans Digit advertises GB2312, so a charset match
    // alone does not guarantee Chinese glyphs. Prefer an exact face first.
    if (charset == FXFONT_GB2312_CHARSET && info->GetFont) {
      if (face && *face) {
        if (auto* font = info->GetFont(info, face)) return font;
      }
      for (const char* name : {"HarmonyOS Sans SC", "Noto Sans CJK SC", "Noto Serif CJK SC"}) {
        if (auto* font = info->GetFont(info, name)) return font;
      }
    }
    return defaultMap_ ? defaultMap_(info, weight, italic, charset, pitch, face, exact)
                       : nullptr;
  }

  inline static decltype(FPDF_SYSFONTINFO::MapFont) defaultMap_ = nullptr;
  const std::vector<std::string> directories_;
  std::vector<const char*> paths_;
  FPDF_SYSFONTINFO* fonts_ = nullptr;
};

#endif  // ZOTPAPER_PDF_SYSTEM_FONTS_H_
