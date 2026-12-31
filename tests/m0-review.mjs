import test from 'node:test'
import assert from 'node:assert/strict'
import { readFileSync } from 'node:fs'
import { createHash } from 'node:crypto'

const dir = '.sdd/m0-baseline/'
const read = path => readFileSync(path, 'utf8').replaceAll('\r\n', '\n')

test('independent M0 decisions cover the reviewed T0 run', () => {
  const raw = read(dir + 'review.json')
  const review = JSON.parse(raw)
  assert.equal(review.run, '1798697251836-0b146b25-a242-4c14-a3a6-ccfedade43bc.json')
  const report = JSON.parse(read(dir + 'runs/' + review.run))
  assert.equal(report.source, '9411f863076c39d13ab09aa353a30c33271292b49f1108d2b51e59d5ff8ebeeb')
  assert.equal(review.source, report.source)
  assert.equal(report.changed, false)
  assert.equal(report.results.filter(r => r.state === 'PASS').length, 9)
  assert.deepEqual(report.results.filter(r => r.state !== 'PASS').map(r => r.state), ['BLOCKED'])
  for (const id of ['SYS-HRK', 'SYS-M0']) {
    const decision = review.decisions[id]
    assert.equal(decision.state, 'PASS', id)
    assert.ok(decision.reason.trim() && decision.evidence.length > 0, id)
  }
  // Preserve the exact independent record, including its scope and limitations.
  assert.equal(createHash('sha256').update(raw).digest('hex'), '4e911c70aa99f1aef4027b28f565823bde01bcedb9670df97cec746a65471bae')
})
