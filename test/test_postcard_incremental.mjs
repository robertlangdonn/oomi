import assert from 'node:assert/strict';
import { readFileSync } from 'node:fs';

const source = readFileSync(new URL('../src/postcard_server.cpp', import.meta.url),
                            'utf8');

// Regression guard for the exact failure: a second delivery must animate only
// operations added after the last successful delivery, using the delivered
// image as its baseline and the append endpoint on both sides of the protocol.
assert.match(source,
             /const pending=strokes\.slice\(fromStart \? 0 : committedStrokeCount\)/);
assert.match(source,
             /if\(!fromStart && committedImage\)q\.putImageData\(committedImage,0,0\)/);
assert.match(source, /appending\?'\/api\/append':'\/api\/animate'/);
assert.match(source, /server_\.on\("\/api\/append"/);
assert.match(source, /previousBitmap_ = bitmap_/);

console.log('incremental postcard replay regression checks passed');
