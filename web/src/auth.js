import { computed, ref } from 'vue'
import { api } from './api'

export const username = ref('')
export const isAdmin = computed(() => !!username.value)

export async function refreshAuth() {
  const session = await api.get('/auth/me')
  username.value = session.role === 'admin' ? session.username : ''
}

export async function login(name, password) {
  const session = await api.post('/auth/login', { username: name, password })
  username.value = session.username
}

export async function logout() {
  await api.post('/auth/logout')
  username.value = ''
}
