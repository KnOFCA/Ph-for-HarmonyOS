import test from 'node:test'
import assert from 'node:assert/strict'
import { readFileSync } from 'node:fs'
import { createHash } from 'node:crypto'

const dir = '.sdd/m2-tap/'
const json = path => JSON.parse(readFileSync(dir + path, 'utf8'))
const digest = path => createHash('sha256').update(readFileSync(path)).digest('hex')

test('M2 independent review covers the unchanged 13 passing checks and both packages', () => {
  const review = json('review.json')
  assert.equal(digest(dir + 'review.json'), 'b37cd9e0f67a6cd27016a18357c9998c66a12009e734a898ab18716e3c60f310')
  assert.equal(review.verdict, 'PASS')
  assert.equal(review.run, '1798701018795-caad8a59-4521-4176-86e8-4c420b8244b3.json')
  const report = json('runs/' + review.run)
  assert.equal(report.changed, false)
  assert.equal(report.source, review.snapshot)
  assert.equal(report.state, 'BLOCKED')
  assert.equal(report.results.length, 14)
  assert.ok(report.results.slice(0, 13).every(r => r.state === 'PASS' && r.code === 0))
  assert.equal(report.results[13].state, 'BLOCKED')
  assert.match(report.results[13].expect, /独立复核/)
  const task = json('task.json')
  assert.deepEqual(task.checks.slice(0, 13), report.task.checks.slice(0, 13))
  assert.equal(task.checks[13].expect, report.task.checks[13].expect)
  const original = json('device.json').hap
  const fixed = json('device-fixed.json').hap
  assert.equal(review.reviewer, '/root/m2_review')
  assert.equal(review.card, report.card)
  assert.equal(review.originalHap, original)
  assert.equal(review.fixedHap, fixed)
  for (const key of ['T1', 'T2', 'T3', 'T4', 'T5', 'hand', 'late', 'sync']) {
    assert.equal(review.decisions[key].state, 'PASS')
    assert.ok(review.decisions[key].reason.trim())
  }
  assert.ok(review.risks.some(risk => risk.includes('M4')))
  assert.notEqual(original, fixed)
  assert.equal(json('hand-150304.json').hap, original)
  assert.equal(json('synthetic-late.json').hap, fixed)
  for (const [path, hash] of Object.entries(review.hashes)) {
    assert.equal(digest(path), hash.toLowerCase(), path)
  }
})
