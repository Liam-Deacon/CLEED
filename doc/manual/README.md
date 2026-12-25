# Manual extraction notes

This directory contains the reStructuredText transcription of `doc/CLEED_Manual.pdf`.
The chapters were compared with the programs and the source code in December 2026.
Examples in the chapters 8, 9, 14 and 17 are calculated by the test `doc.manual_examples`.

## Method

- The PDF uses Type 3 fonts, so direct `pdftotext` output is mostly illegible.
- We used OCR (`ocrmypdf --force-ocr`) to generate an OCR-backed PDF for text extraction.
- The OCR text is used as a starting point, then manually cleaned into RST.
- Figures are referenced as TODO placeholders; see `doc/manual/figures-and-tables.rst`.
- Tables and their differences from the PDF are listed there with page numbers.
- PNGs of the printed equations are stored in `doc/manual/verify/equations`.

## Known verification tasks

- Draw the four figures (`Figure TODO`). The PDF does not contain them ("Figure ??").
- Check the bibliography entries which are not in the PDF (from 68 on), and the DOI links.
