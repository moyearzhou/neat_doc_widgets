// Compile as for pdf_raster_pixels_test.cpp. Pass the DevEco SDK previewer's
// full fonts directory (including HarmonyOS Sans Digit and Sans SC) as argv[1].
#include <cassert>
#include <cstdio>
#include <iostream>
#include <string>
#include <vector>

#include "../src/main/cpp/pdf_system_fonts.h"

namespace {
// Self-contained, non-embedded GBK-EUC-H text (中文) and a Latin control.
// Build a valid xref without checking in an article or any proprietary fonts.
std::string Sample() {
  const std::string content = "BT /CN 40 Tf 10 15 Td <D6D0CEC4> Tj /EN 32 Tf 100 0 Td (ABC) Tj ET";
  const std::vector<std::string> objects = {
      "<< /Type /Catalog /Pages 2 0 R >>",
      "<< /Type /Pages /Kids [3 0 R] /Count 1 >>",
      "<< /Type /Page /Parent 2 0 R /MediaBox [0 0 200 60] /Contents 4 0 R "
      "/Resources << /Font << /CN 5 0 R /EN 7 0 R >> >> >>",
      "<< /Length " + std::to_string(content.size()) + " >>\nstream\n" + content + "\nendstream",
      "<< /Type /Font /Subtype /Type0 /BaseFont /MissingSong_GBK "
      "/Encoding /GBK-EUC-H /DescendantFonts [6 0 R] >>",
      "<< /Type /Font /Subtype /CIDFontType2 /BaseFont /MissingSong_GBK "
      "/CIDSystemInfo << /Registry (Adobe) /Ordering (GB1) /Supplement 2 >> >>",
      "<< /Type /Font /Subtype /Type1 /BaseFont /Helvetica >>"};
  std::string pdf = "%PDF-1.6\n";
  const auto count = std::to_string(objects.size() + 1);
  std::string xref = "xref\n0 " + count + "\n0000000000 65535 f \n";
  for (size_t i = 0; i < objects.size(); ++i) {
    char offset[32];
    std::snprintf(offset, sizeof(offset), "%010zu 00000 n \n", pdf.size());
    xref += offset;
    pdf += std::to_string(i + 1) + " 0 obj\n" + objects[i] + "\nendobj\n";
  }
  return pdf + xref + "trailer\n<< /Size " + count + " /Root 1 0 R >>\nstartxref\n" +
         std::to_string(pdf.size()) + "\n%%EOF\n";
}

int Ink(FPDF_PAGE page, int width, int scale, int tileX) {
  FPDF_BITMAP bitmap = FPDFBitmap_Create(width, 60 * scale, 0);
  assert(bitmap);
  FPDFBitmap_FillRect(bitmap, 0, 0, width, 60 * scale, 0xFFFFFFFF);
  FPDF_RenderPageBitmap(bitmap, page, -tileX, 0, 200 * scale, 60 * scale, 0,
                        FPDF_ANNOT | FPDF_LCD_TEXT);
  auto* data = static_cast<unsigned char*>(FPDFBitmap_GetBuffer(bitmap));
  int count = 0;
  for (int y = 0; y < 60 * scale; ++y) {
    for (int x = 0; x < width; ++x) {
      if (data[y * FPDFBitmap_GetStride(bitmap) + 4 * x] < 160) ++count;
    }
  }
  FPDFBitmap_Destroy(bitmap);
  return count;
}

void Check(const char* directory, bool expectChinese) {
  PdfiumLibrary library({directory});
  const auto pdf = Sample();
  auto document = FPDF_LoadMemDocument64(pdf.data(), pdf.size(), nullptr);
  assert(document);
  auto page = FPDF_LoadPage(document, 0);
  assert(page);
  const int latin = Ink(page, 100, 1, 100);
  const int full = Ink(page, 200, 1, 0);
  const int tile = Ink(page, 180, 2, 10);
  assert(latin > 100);
  if (expectChinese) {
    assert(full - latin > 200 && tile > 800);
  } else {
    assert(full == latin && tile == 0);
  }
  FPDF_ClosePage(page);
  FPDF_CloseDocument(document);
}
}  // namespace

int main(int argc, char** argv) {
  assert(argc == 2);
  Check("/nonexistent-pdf-font-directory", false);
  Check(argv[1], true);
  Check(argv[1], true);  // Teardown and re-initialization must be safe.
  std::cout << "PASS: missing GBK face, full page, zoom tile and Latin control\n";
}
