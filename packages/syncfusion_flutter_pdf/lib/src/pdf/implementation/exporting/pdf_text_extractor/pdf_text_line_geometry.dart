part of 'pdf_text_extractor.dart';

// A separately drawn space can have a different font size (and box top)
// from the words on its baseline. Do not relax line detection for visible
// glyphs, superscripts or rotated text.
({Rect bounds, bool endsLine})? _inlineSpace(
  ImageRenderer renderer,
  int elementIndex,
  int glyphIndex,
) {
  final TextElement space = renderer.extractTextElement[elementIndex];
  if (elementIndex == 0 || glyphIndex == 0 || space.renderedText != ' ') {
    return null;
  }
  final TextElement previous = renderer.extractTextElement[elementIndex - 1];
  final List<Glyph> glyphs = renderer.imageRenderGlyphList;
  final Glyph glyph = glyphs[glyphIndex];
  final Glyph left = glyphs[glyphIndex - 1];
  if (glyph.toUnicode != ' ' ||
      left.toUnicode.isEmpty ||
      glyph.isRotated ||
      left.isRotated ||
      space.textLineMatrix == null ||
      space.textLineMatrix!.offsetY != previous.textLineMatrix?.offsetY) {
    return null;
  }
  // Different transforms can reuse local baselines. Require proximity in
  // page coordinates too, and never bridge columns with a stretched space.
  final Rect before = left.boundingRect;
  final Rect box = glyph.boundingRect;
  if (before.top >= box.bottom ||
      box.top >= before.bottom ||
      (box.left - before.right).abs() > before.height) {
    return null;
  }
  if (glyphIndex + 1 < glyphs.length) {
    final Glyph right = glyphs[glyphIndex + 1];
    if (right.toUnicode.isEmpty || right.isRotated) {
      return (bounds: box, endsLine: true);
    }
    final Rect after = right.boundingRect;
    final double gap = after.left - before.right;
    if (after.top.toInt() == before.top.toInt() && gap.abs() <= before.height) {
      // Justification can make the actual gap wider than the space's font
      // advance. Cover that gap once so the viewer won't infer another space.
      final Rect bounds =
          gap > 0
              ? Rect.fromLTRB(
                before.right,
                before.top,
                after.left,
                before.bottom,
              )
              : box;
      return (bounds: bounds, endsLine: false);
    }
  }
  return (bounds: box, endsLine: true);
}

// Keep selection and word bounds in sync without modifying the renderer's
// original glyphs, which can also be used for search.
TextWord _spaceWord(TextElement element, Glyph glyph, Rect bounds) {
  final TextGlyph space = TextGlyphHelper.initialize(
    glyph.toUnicode,
    element.fontName,
    element.fontStyle,
    bounds,
    element.fontSize,
    glyph.isRotated,
  );
  return TextWordHelper.initialize(
    ' ',
    element.fontName,
    element.fontStyle,
    <TextGlyph>[space],
    bounds,
    element.fontSize,
  );
}
