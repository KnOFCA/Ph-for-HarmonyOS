import assert from 'node:assert/strict'
import { readFileSync } from 'node:fs'
import test from 'node:test'

const read = path => readFileSync(path, 'utf8')

test('M3 archive keeps manual evidence, postponed work and formal acceptance separate', () => {
  for (const file of ['README.md', 'TASKS.md', 'VALIDATION.md', 'docs/ROADMAP.md', 'docs/changes/CHANGELOG.md']) {
    assert.ok(read(file).includes('.sdd/m3-song/review.json'), file)
  }
  const summary = read('VALIDATION.md').split('## M3 双轨 · 已归档')[1]
  for (const phrase of ['90P', '198P', 'hand.json', 'feedback.json', '谱面打磨', '点击反馈', 'M4', '产品验收与发布均未签署']) {
    assert.ok(summary.includes(phrase), phrase)
  }
  for (const name of ['rhythm-rules', 'library-results', 'harmony-runtime']) {
    const path = 'specs/product/' + name + '/'
    assert.ok(read(path + 'validation.md').includes('.sdd/m3-song/review.json'))
    assert.match(read(path + 'tasks.md'), /M3.*已复核/)
    assert.match(read(path + 'spec.md'), /^approval: Pending$/m)
    assert.match(read(path + 'spec.md'), /^release_status: NotAccepted$/m)
  }
})
