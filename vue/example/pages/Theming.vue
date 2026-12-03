<script setup lang="ts">
import Code from "../ui/Code.vue";
import Page from "./Page.vue";
import Example from "./Example.vue";
import CornersDemo from "./CornersDemo.vue";

const toolbar = `.toolbar {
  --lg-fill: #ff2d55;
  --lg-glass: rgb(255 255 255 / 0.2);
  --lg-glass-dispersion: 1;
}`;
const press = `:root {
  --lg-press-stretch: none;
}`;
const corners = `:root {
  --lg-corner-shape: squircle;
}`;

const TOKENS: [string, string][] = [
  ["--lg-glass", "The glass's tint."],
  ["--lg-blur", "How far glass frosts its backdrop, in px."],
  ["--lg-glass-bend", "How far the rim bends, as a share of the bevel's width. Below 0 it bends the other way, squeezing the picture at the rim as a magnifying glass does."],
  ["--lg-glass-depth", "Over a picture, the bevel's width as a share of half the glass's shorter side. At 1 the glass is a dome: a lens. Glass only; the controls' lenses are tuned."],
  ["--lg-glass-dispersion", "How far the rim splits colours. 0 turns it off."],
  ["--lg-glass-zoom", "Over a picture, how much the glass magnifies it about its centre. 1 by default. Glass only."],
  ["--lg-rim-shine", "How bright the light on the rim is, from 0 to 1."],
  ["--lg-press-stretch", "Whether a drag stretches and squashes pressed glass: normal, the default, or none."],
  ["--lg-corner-shape", "The shape of every corner: round, the default, or squircle."],
  ["--lg-fill", "The accent colour of filled buttons and sliders."],
  ["--lg-on", "A switch's track when on."],
  ["--lg-off", "A switch's track when off."],
  ["--lg-destructive", "The colour of destructive actions."],
  ["--lg-foreground", "Text and icons on glass."],
];
</script>

<template>
  <Page title="Theming" lead="Every colour and every property of the glass is a CSS custom property. Set them on any ancestor.">
    <Code :code="toolbar" />
    <div class="props">
      <table>
        <thead>
          <tr>
            <th>Property</th>
            <th>What it sets</th>
          </tr>
        </thead>
        <tbody>
          <tr v-for="[name, text] in TOKENS" :key="name">
            <td><code>{{ name }}</code></td>
            <td>{{ text }}</td>
          </tr>
        </tbody>
      </table>
    </div>
    <p>
      Glass turns opaque under <code>prefers-reduced-transparency</code> and <code>prefers-contrast: more</code>, and its springs
      settle at once under <code>prefers-reduced-motion</code>.
    </p>
    <h2 id="stretch-and-squash">Stretch and squash</h2>
    <p>
      Pressed and dragged, glass stretches along the drag, squashes across it and follows the pointer a little. To turn that off, set
      <code>--lg-press-stretch</code> to <code>none</code>: on <code>:root</code> for the whole app. The glass still lights up and grows
      under the press.
    </p>
    <Code :code="press" />
    <p>
      <code>normal</code>, the default, turns it back on for what's inside. It reaches everything that answers a press this way:
      <code>Button</code>, <code>Toolbar</code>, <code>Stepper</code>, interactive <code>Glass</code> and a menu's card. Press each of
      these, and drag.
    </p>
    <Example name="press" :height="240" />
    <h2 id="corners">Corners</h2>
    <p>
      Corners are round. For squircles, set <code>--lg-corner-shape</code> to <code>squircle</code>: on <code>:root</code> for the whole
      app.
    </p>
    <Code :code="corners" />
    <CornersDemo />
    <p>
      For one piece of glass, set CSS's
      <a href="https://developer.mozilla.org/en-US/docs/Web/CSS/corner-shape" target="_blank" rel="noreferrer">
        <code>corner-shape</code>
      </a>
      on it instead. It works in Chrome and Edge 139 and Safari 27.3. Other browsers keep corners round.
    </p>
    <h2 id="refraction">Refraction</h2>
    <p>
      Glass bends what's behind it. To turn that off, put <code>data-glisse-refraction="off"</code> on any ancestor:
      <code>&lt;html&gt;</code> for the whole app. The glass keeps its frost, its tint and the light on its rim.
    </p>
    <Code code='&lt;html data-glisse-refraction="off"&gt;' />
    <p>
      Remove it, or set it to <code>"on"</code>, to turn bending back on. The nearest one above the glass decides, so a part of the page
      can differ from the rest, and it can change at any time. Menus open outside that part: set it on <code>&lt;html&gt;</code> to reach
      them.
    </p>
    <Example name="refraction" scene="sky" :height="320" />
    <p>In Chrome, bending is most of what glass costs. A page with a lot of large glass runs smoother without it.</p>
  </Page>
</template>
