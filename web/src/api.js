// 与 C++ 后端通信的极简封装：失败时抛出带后端中文提示的 Error
async function request(method, path, body) {
  const res = await fetch('/api' + path, {
    method,
    headers: body === undefined ? {} : { 'Content-Type': 'application/json' },
    body: body === undefined ? undefined : JSON.stringify(body)
  })
  const data = await res.json().catch(() => ({}))
  if (res.status === 401 && path !== '/auth/login') window.dispatchEvent(new Event('gym-session-ended'))
  if (!res.ok) throw new Error(data.error || `请求失败（HTTP ${res.status}）`)
  return data
}

export const api = {
  get: (path, query = {}) => {
    const qs = new URLSearchParams(Object.entries(query).filter(([, v]) => v !== '' && v != null))
    return request('GET', qs.size ? `${path}?${qs}` : path)
  },
  post: (path, body = {}) => request('POST', path, body),
  put: (path, body = {}) => request('PUT', path, body),
  del: (path) => request('DELETE', path)
}

export const yuan = (v) => (v == null ? '—' : '¥' + Number(v).toFixed(2))

// 加载下拉选项（会员、课程、教练、场地、会员类型）
export const options = {
  members: async () =>
    (await api.get('/members')).map((m) => ({
      value: m.memberId,
      label: `${m.name}（${m.memberId}）`,
      raw: m
    })),
  courses: async () =>
    (await api.get('/courses')).map((c) => ({
      value: c.courseNum,
      label: `${c.name}（${c.courseNum}）· ${yuan(c.price)}/课时`,
      raw: c
    })),
  coaches: async () =>
    (await api.get('/coaches')).map((c) => ({ value: c.coachId, label: `${c.name}（${c.coachId}）` })),
  venues: async () =>
    (await api.get('/venues')).map((v) => ({
      value: v.venueId,
      label: `${v.name}（容量 ${v.capacity}）`,
      raw: v
    })),
  types: async () =>
    (await api.get('/member-types')).map((t) => ({
      value: t.typeId,
      label: `${t.name}（实付 ${t.percent}%）`
    }))
}
