import test from 'node:test'
import assert from 'node:assert/strict'
import { readFileSync } from 'node:fs'

test('M1 archive keeps the route decision and outstanding work visible', () => {
  const read = path => readFileSync(path, 'utf8')
  const roadmap = read('docs/ROADMAP.md')
  assert.match(roadmap, /FAST.*NORMAL/)
  assert.match(roadmap, /M2.*重估.*人日/)
  for (const file of ['docs/ROADMAP.md', 'VALIDATION.md', 'TASKS.md']) {
    assert.ok(read(file).includes('.sdd/m1-tablet/review.json'), file)
  }
  const runtime = read('specs/product/harmony-runtime/validation.md')
  assert.match(runtime, /轮间.*断开/)
  assert.match(runtime, /完整 T6/)
  assert.match(read('VALIDATION.md'), /M1.*已归档/)
  const spec = read('specs/product/harmony-runtime/spec.md')
  assert.match(spec, /^approval: Pending$/m)
  assert.match(spec, /^release_status: NotAccepted$/m)
})
