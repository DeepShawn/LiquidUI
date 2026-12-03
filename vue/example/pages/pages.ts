import { h, type VNode } from "vue";

import { COMPONENTS } from "./components";
import ComponentPage from "./ComponentPage.vue";
import Installation from "./Installation.vue";
import Introduction from "./Introduction.vue";
import ModalTryouts from "./ModalTryouts.vue";
import Skill from "./Skill.vue";
import Theming from "./Theming.vue";

export interface Route {
  path: string;
  title: string;
  render: () => VNode;
}

export const SECTIONS: { title: string; routes: Route[] }[] = [
  {
    title: "Getting started",
    routes: [
      { path: "/", title: "Introduction", render: () => h(Introduction) },
      { path: "/docs/installation", title: "Installation", render: () => h(Installation) },
      { path: "/docs/theming", title: "Theming", render: () => h(Theming) },
      { path: "/docs/skill", title: "Agent skill", render: () => h(Skill) },
    ],
  },
  {
    title: "Components",
    routes: Object.entries(COMPONENTS).map(([slug, doc]) => ({
      path: `/docs/components/${slug}`,
      title: doc.title,
      render: () => h(ComponentPage, { doc }),
    })),
  },
];

export const TRYOUT: Route = { path: "/try/modals", title: "Modal try-outs", render: () => h(ModalTryouts) };
export const ROUTES = SECTIONS.flatMap((section) => section.routes);
