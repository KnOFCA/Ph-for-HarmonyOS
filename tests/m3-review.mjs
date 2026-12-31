import assert from 'node:assert/strict'
import { createHash } from 'node:crypto'
import { readFileSync } from 'node:fs'
import test from 'node:test'

const read = path => readFileSync(path, 'utf8')
const dir = '.sdd/m3-song/'
const record = name => JSON.parse(read(dir + name + '.json'))
const digest = file => createHash('sha256').update(readFileSync(file)).digest('hex')

test('M3 independent review matches the reviewed run and installed package', () => {
  const review = record('review')
  assert.equal(digest(dir + 'review.json'), 'f4cf8dd08fdc0bb3696a684f50f4679c22afcda7c67a8fed9aa698b9a7ecc7a8')
  assert.equal(review.verdict, 'PASS')
  assert.equal(review.reviewer, '/root/m3_review')
  assert.equal(review.run, '1798717201212-72eb7a00-3de7-4b76-ab1a-5ca959de52d7.json')
  const report = JSON.parse(read(dir + 'runs/' + review.run))
  assert.equal(report.changed, false)
  assert.equal(report.source, review.snapshot)
  assert.equal(report.card, review.card)
  assert.equal(report.state, 'BLOCKED')
  assert.equal(report.results.length, 12)
  assert.ok(report.results.slice(0, 11).every(item => item.state === 'PASS' && item.code === 0))
  assert.equal(report.results[11].state, 'BLOCKED')
  const task = record('task')
  assert.deepEqual(task.checks.slice(0, 11), report.task.checks.slice(0, 11))
  assert.equal(task.checks[11].expect, report.task.checks[11].expect)
  for (const name of ['assets', 'device', 'feedback', 'hand']) assert.equal(record(name).hap, review.hap)
  assert.deepEqual(record('assets').sources, record('device').sources)
  for (const key of ['T3', 'T4', 'T5', 'device', 'hand']) {
    assert.equal(review.decisions[key].state, 'PASS', key)
    assert.ok(review.decisions[key].reason.trim(), key)
  }
})
