import test from 'node:test'
import assert from 'node:assert/strict'
import { readFileSync } from 'node:fs'

const read = file => readFileSync(file, 'utf8')

test('M2 archive separates the original session, fix, deferred calibration and approval', () => {
  for (const file of ['README.md', 'TASKS.md', 'VALIDATION.md', 'docs/ROADMAP.md', 'docs/changes/CHANGELOG.md']) {
    assert.ok(read(file).includes('.sdd/m2-tap/review.json'), file)
  }
  const summary = read('VALIDATION.md').split('## M2 · 已归档').at(-1)
  assert.match(summary, /936764/)
  assert.match(summary, /模拟点击/)
  assert.match(summary, /M4.*偏移/)
  assert.match(summary, /产品验收.*发布/)
  for (const name of ['rhythm-rules', 'library-results', 'harmony-runtime']) {
    const dir = 'specs/product/' + name
    assert.match(read(dir + '/tasks.md'), /M2.*已复核/)
    assert.ok(read(dir + '/validation.md').includes('.sdd/m2-tap/review.json'))
    const spec = read(dir + '/spec.md')
    assert.match(spec, /^approval: Pending$/m)
    assert.match(spec, /^release_status: NotAccepted$/m)
  }
})
