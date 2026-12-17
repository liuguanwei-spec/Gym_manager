import { createRouter, createWebHistory } from 'vue-router'

import { isAdmin, refreshAuth, username } from './auth'

export const pages = [
  { path: '/', guest: true, name: '访客首页', icon: 'Trophy', component: () => import('./views/Home.vue') },
  { path: '/dashboard', name: '数据概览', icon: 'DataBoard', component: () => import('./views/Dashboard.vue') },
  { path: '/members', name: '会员管理', icon: 'User', component: () => import('./views/Members.vue') },
  { path: '/accounts', name: '充值与购课记录', icon: 'Wallet', component: () => import('./views/Accounts.vue') },
  { path: '/courses', public: true, name: '课程管理', icon: 'Reading', component: () => import('./views/Courses.vue') },
  { path: '/coaches', public: true, name: '教练管理', icon: 'Avatar', component: () => import('./views/Coaches.vue') },
  { path: '/schedules', public: true, name: '课程排课', icon: 'Calendar', component: () => import('./views/Schedules.vue') },
  { path: '/bookings', name: '预约与签到', icon: 'Tickets', component: () => import('./views/Bookings.vue') },
  { path: '/venues', public: true, name: '场地管理', icon: 'OfficeBuilding', component: () => import('./views/Venues.vue') },
  { path: '/member-types', public: true, name: '会员类型与折扣', icon: 'Discount', component: () => import('./views/MemberTypes.vue') }
]

const router = createRouter({
  history: createWebHistory(),
  routes: [
    { path: '/login', component: () => import('./views/Login.vue'), meta: { title: '管理员登录' } },
    ...pages.map(p => ({ ...p, meta: { title: p.name, admin: !p.public && !p.guest } })),
    { path: '/:pathMatch(.*)*', redirect: '/' }]
})

router.beforeEach(async to => {
  try { await refreshAuth() } catch { username.value = '' }
  if (to.meta.admin && !isAdmin.value) return { path: '/login', query: { next: to.path } }
  if (isAdmin.value && ['/', '/login'].includes(to.path)) return '/dashboard'
})

window.addEventListener('gym-session-ended', () => {
  username.value = ''
  router.replace('/login')
})

export default router
