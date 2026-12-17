import { createApp } from 'vue'
import { ElLoading } from 'element-plus'
import {
  ArrowRight, Avatar, Calendar, DataBoard, Discount, Menu, OfficeBuilding, Plus,
  Reading, Refresh, Search, ShoppingCart, Tickets, Trophy, User, UserFilled, Wallet
} from '@element-plus/icons-vue'
import 'element-plus/dist/index.css'
import './style.css'
import App from './App.vue'
import router from './router'

const app = createApp(App)
const icons = {
  ArrowRight, Avatar, Calendar, DataBoard, Discount, Menu, OfficeBuilding, Plus,
  Reading, Refresh, Search, ShoppingCart, Tickets, Trophy, User, UserFilled, Wallet
}
for (const [name, component] of Object.entries(icons)) app.component(name, component)
app.use(ElLoading)
app.use(router)
app.mount('#app')
