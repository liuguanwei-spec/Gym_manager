import { createRouter, createWebHistory } from 'vue-router'

export const pages = [
  { path: '/', name: '数据概览', icon: 'DataBoard', component: () => import('./views/Dashboard.vue') },
  { path: '/members', name: '会员管理', icon: 'User', component: () => import('./views/Members.vue') },
  { path: '/accounts', name: '充值与购课记录', icon: 'Wallet', component: () => import('./views/Accounts.vue') },
  { path: '/courses', name: '课程管理', icon: 'Reading', component: () => import('./views/Courses.vue') },
  { path: '/coaches', name: '教练管理', icon: 'Avatar', component: () => import('./views/Coaches.vue') },
  { path: '/schedules', name: '课程排课', icon: 'Calendar', component: () => import('./views/Schedules.vue') },
  { path: '/bookings', name: '预约与签到', icon: 'Tickets', component: () => import('./views/Bookings.vue') },
  { path: '/venues', name: '场地管理', icon: 'OfficeBuilding', component: () => import('./views/Venues.vue') },
  { path: '/member-types', name: '会员类型与折扣', icon: 'Discount', component: () => import('./views/MemberTypes.vue') }
]

export default createRouter({
  history: createWebHistory(),
  routes: [...pages.map((p) => ({ ...p, meta: { title: p.name } })), { path: '/:pathMatch(.*)*', redirect: '/' }]
})
