// Copyright 2020 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "src/compiler/representation-graph.h"
#include <fstream>
#include "src/compiler/representation-change.h"

// #define RG_TRACE(...) do { std::cout << __VA_ARGS__ ;}while(false);
#define RG_TRACE_IF(cond, ...)  \
  do {                          \
    if (cond) {                 \
      std::cout << __VA_ARGS__; \
    }                           \
  } while (false);

#ifndef RG_TRACE
#define RG_TRACE(...) ((void)0)
#endif
#ifndef RG_TRACE_IF
#define RG_TRACE_IF(cond, ...) ((void)cond)
#endif

namespace v8 {
namespace internal {
namespace compiler {

RepresentationGraph::RepresentationGraph(Zone* zone)
    : zone_(zone),
      conversions_(zone),
      nodes_(zone),
      node_map_(zone),
      trace_this(false) {}

std::size_t RepresentationGraph::GetOrAddNode(const Representation& rep) {
  auto it = node_map_.find(rep);
  if (it == node_map_.end()) {
    const std::size_t id = nodes_.size();
    nodes_.emplace_back(id, rep, ZoneVector<Transition>{zone_});
    it = node_map_.insert(std::make_pair(rep, id)).first;
  }
  return it->second;
}

void RepresentationGraph::RegisterOperator(std::string name, const Operator* op,
                                           Representation input_representation,
                                           Representation output_representation,
                                           Truncation truncation,
                                           bool requires_effect) {
  //  auto it = std::find_if(conversions_.begin(), conversions_.end(),
  //                         [op](const auto desc) { return desc->op == op; });
  //  DCHECK_EQ(it, conversions_.end()); // To handle both SignedSmall and
  //  Signed32 with the same operator, this has to be disabled for now.
  //  USE(it);

  conversions_.push_back(new (zone_) ConversionOperatorDesc{
      std::move(name), op, input_representation, output_representation,
      truncation, requires_effect});
  const std::size_t in_id = GetOrAddNode(input_representation);
  const std::size_t out_id = GetOrAddNode(output_representation);

  ZoneVector<const ConversionOperatorDesc*> operators(zone_);
  operators.push_back(conversions_.back());
  nodes_[in_id].transitions.emplace_back(out_id, truncation,
                                         std::move(operators));

  RG_TRACE("[RG] Operator registered: "
           << op->mnemonic() << " (" << input_representation << " -> "
           << output_representation << ")" << std::endl);
}

void RepresentationGraph::RegisterOperator(std::string name, const Operator* op,
                                           Representation input_representation,
                                           Representation output_representation,
                                           bool requires_effect) {
  RegisterOperator(std::move(name), op, input_representation,
                   output_representation, Truncation::Any(), requires_effect);
}

void RepresentationGraph::RegisterOperator(
    std::string name,
    std::function<const Operator*(const FeedbackSource&)> factory,
    Representation input_representation, Representation output_representation,
    Truncation truncation, bool requires_effect) {
  conversions_.push_back(new (zone_) ConversionOperatorDesc{
      std::move(name), std::move(factory), input_representation,
      output_representation, truncation, requires_effect});
  const std::size_t in_id = GetOrAddNode(input_representation);
  const std::size_t out_id = GetOrAddNode(output_representation);

  ZoneVector<const ConversionOperatorDesc*> operators(zone_);
  operators.push_back(conversions_.back());
  nodes_[in_id].transitions.emplace_back(out_id, truncation,
                                         std::move(operators));

  RG_TRACE("[RG] Operator registered: Factory ("
           << input_representation << " -> " << output_representation << ")"
           << std::endl);
}

void RepresentationGraph::RegisterOperator(
    std::string name,
    std::function<const Operator*(const FeedbackSource&)> factory,
    Representation input_representation, Representation output_representation,
    bool requires_effect) {
  RegisterOperator(std::move(name), std::move(factory), input_representation,
                   output_representation, Truncation::Any(), requires_effect);
}

void RepresentationGraph::AddEpsilonTransition(
    Representation output_representation, Representation use_representation) {
  const std::size_t in_id = GetOrAddNode(output_representation);
  const std::size_t out_id = GetOrAddNode(use_representation);
  AddEpsilonTransition(in_id, out_id);
}

void RepresentationGraph::AddEpsilonTransition(std::size_t in_id,
                                               std::size_t out_id) {
  conversions_.push_back(new (zone_) ConversionOperatorDesc{
      "", nullptr, nodes_[in_id].representation, nodes_[out_id].representation,
      Truncation::Any(), false});
  ZoneVector<const ConversionOperatorDesc*> operators(zone_);
  operators.push_back(conversions_.back());
  nodes_[in_id].transitions.emplace_back(out_id, Truncation::Any(),
                                         std::move(operators));

  RG_TRACE("[RG] Epsilon transition added: "
           << nodes_[in_id].representation << " -> "
           << nodes_[out_id].representation << std::endl);
}

bool RepresentationGraph::FindConversion(
    Representation output, Representation use, const UseInfo& use_info,
    bool may_have_effect, ZoneVector<const Operator*>* conversions_out) {
  ZoneVector<std::size_t> stack(zone_);
  ZoneVector<ZoneVector<const ConversionOperatorDesc*>> acc(zone_);
  ZoneVector<const ConversionOperatorDesc*> conversions(zone_);
  const Type result_type = Type::Intersect(output.type, use.type, zone_);

  RG_TRACE_IF(trace_this,
              "[RG] FindConversion(\n"
              "       output="
                  << output
                  << "\n"
                     "       use="
                  << use
                  << "\n"
                     "       use_info={\n"
                     "         representation="
                  << use_info.representation()
                  << "\n"
                     "         truncation="
                  << use_info.truncation().description()
                  << "\n"
                     "         type_check="
                  << use_info.type_check()
                  << "}\n"
                     "       may_have_effect="
                  << (may_have_effect ? "true" : "false") << ")\n");

  for (const auto& n : nodes_) {
    // Discard mismatching representations.
    if (output.representation != n.representation.representation) {
      RG_TRACE_IF(trace_this, "[RG] Discard start node "
                                  << n.id << " (representation mismatch)\n");
      continue;
    }
    // Discard mismatching types.
    if (!output.type.Is(n.representation.type)) {
      RG_TRACE_IF(trace_this,
                  "[RG] Discard start node " << n.id << " (type mismatch)\n");
      continue;
    }

    RG_TRACE_IF(trace_this, "[RG] Chose start node " << n.id << "\n");

    // We have a matching source now, consider transitions.
    stack.push_back(n.id);
    FindConversionImpl(n.id, output.type, result_type, use,
                       use_info.truncation(), may_have_effect, &stack, false,
                       &conversions, &acc);
    stack.pop_back();
    DCHECK(stack.empty());
  }

  if (acc.empty()) {
    RG_TRACE("[RG] No conversion found: " << output << " -> " << use
                                          << std::endl);
    return false;
  }

  RG_TRACE("[RG] Conversion: "
           << output << " -> " << use << " ("
           << use_info.truncation().description()
           << (may_have_effect ? ", allow effect)\n  Found candidates:\n"
                               : ", disallow effect)\n  Found candidates:\n"));
  std::size_t min_index = 0;
  std::size_t min_cost = std::numeric_limits<std::size_t>::max();
  bool min_requires_effect = false;
  for (std::size_t i = 0; i < acc.size(); ++i) {
    std::size_t cost = 0;
    bool requires_effect = false;
    std::size_t current_node = GetOrAddNode(acc[i][0]->input());
    RG_TRACE("    <" << i << ">: [" << current_node << "]");
    for (const auto& conversion : acc[i]) {
      const std::size_t in_node = GetOrAddNode(conversion->input());
      if (in_node != current_node) {
        // Spontaneous transition.
        RG_TRACE("~>[" << in_node << "]");
      }
      current_node = GetOrAddNode(conversion->output());
      if (!conversion->IsEpsilon()) {
        RG_TRACE("--" << conversion->GetName() << "-->[" << current_node
                      << "]");
      } else {
        RG_TRACE("->[" << current_node << "]");
      }
      cost += conversion->GetCost();
      requires_effect = requires_effect || conversion->RequiresEffect();
    }
    RG_TRACE(" (" << cost << (requires_effect ? " + EFFECT)\n" : ")\n"));
    if (cost < min_cost || (min_requires_effect && !requires_effect)) {
      min_cost = cost;
      min_index = i;
      min_requires_effect = requires_effect;
    }
  }

  RG_TRACE("  Chose: " << min_index << " (" << min_cost << ")" << std::endl);
  conversions_out->clear();
  for (const auto& conversion : acc[min_index]) {
    if (auto op = conversion->CreateOperator(use_info.feedback())) {
      conversions_out->push_back(op);
    }
  }
  return true;
}

void RepresentationGraph::FindConversionImpl(
    std::size_t current, const Type& output_type, const Type& result_type,
    const Representation& use, const Truncation& truncation,
    bool may_have_effect, ZoneVector<std::size_t>* stack,
    bool allow_next_spontaneous,
    ZoneVector<const ConversionOperatorDesc*>* conversions_out,
    ZoneVector<ZoneVector<const ConversionOperatorDesc*>>* acc) {
  for (const auto& t : nodes_[current].transitions) {
    // Discard cycles.
    if (std::find(stack->begin(), stack->end(), t.destination_id) !=
        stack->end()) {
      RG_TRACE_IF(trace_this, "[RG] Discard transition to " << t.destination_id
                                                            << " (cycle)\n");
      continue;
    }
    // Discard non-allowed truncations.
    if (!truncation.IsLessGeneralThan(t.truncation)) {
      RG_TRACE_IF(trace_this, "[RG] Discard transition to "
                                  << t.destination_id
                                  << " (truncation too restrictive)\n");
      continue;
    }

    const auto& destination_n = nodes_[t.destination_id];
    const Type produced_type = Type::Intersect(
        destination_n.representation.type, output_type /*use.type*/, zone_);

    // Discard effectful operations if we don't have access to effect chain.
    if (!may_have_effect &&
        std::any_of(t.operators.begin(), t.operators.end(),
                    [](const auto op) { return op->RequiresEffect(); })) {
      RG_TRACE_IF(trace_this, "[RG] Discard transition to "
                                  << t.destination_id
                                  << " (requires effect)\n");
      continue;
    }

    if (!result_type.Is(destination_n.representation.type)) {
      RG_TRACE_IF(trace_this, "[RG] Discard transition to "
                                  << t.destination_id << " (type mismatch)\n");
      continue;
    }

    // This is a valid transition (we ignore representation here for now).
    RG_TRACE_IF(trace_this,
                "[RG] Transitioning to node " << t.destination_id << "\n");
    stack->push_back(t.destination_id);
    conversions_out->insert(conversions_out->end(), t.operators.begin(),
                            t.operators.end());

    //      std::cout << std::string(stack->size(), ' ') << "valid transition:
    //      " << destination_n.id << std::endl;

    // If this is a match already, add to accumulator.
    if (result_type.Equals(produced_type) &&
        destination_n.representation.representation == use.representation) {
      acc->push_back(*conversions_out);
    } else {
      // Otherwise search recursively.
      FindConversionImpl(destination_n.id, output_type, result_type, use,
                         truncation, may_have_effect, stack, true,
                         conversions_out, acc);
    }
    // Pop stacks.
    stack->pop_back();
    for (std::size_t i = 0; i < t.operators.size(); ++i) {
      conversions_out->pop_back();
    }

    RG_TRACE_IF(trace_this, "[RG] Returned to node " << current << " (from "
                                                     << t.destination_id
                                                     << ")\n");
  }

  // Consider spontaneous transitions.
  if (allow_next_spontaneous) {
    for (const auto& n : nodes_) {
      // Discard cycles.
      if (std::find(stack->begin(), stack->end(), n.id) != stack->end()) {
        RG_TRACE_IF(trace_this,
                    "[RG] Discard spontaneous to " << n.id << " (cycle)\n");
        continue;
      }
      if (n.representation.representation !=
          nodes_[current].representation.representation) {
        RG_TRACE_IF(trace_this, "[RG] Discard spontaneous to "
                                    << n.id << " (representation mismatch)\n");
        continue;
      }

      // Discard nodes we visited through normal transitions already.
      if (std::find_if(nodes_[current].transitions.begin(),
                       nodes_[current].transitions.end(),
                       [&](const Transition& t) {
                         return t.destination_id == n.id;
                       }) != nodes_[current].transitions.end()) {
        RG_TRACE_IF(trace_this, "[RG] Discard spontaneous to "
                                    << n.id << " (normal transition)\n");
        continue;
      }

      if (!Type::Intersect(nodes_[current].representation.type, output_type,
                           zone_)
               .Is(n.representation.type)) {
        RG_TRACE_IF(trace_this, "[RG] Discard spontaneous to "
                                    << n.id << " (type mismatch)\n");
        continue;
      }

      // This is a valid spontaneous transition.
      RG_TRACE_IF(trace_this,
                  "[RG] Transitioning (spontaneous) to node " << n.id << "\n");
      stack->push_back(n.id);
      // No need to check for final node as previous node would have matched
      // already?
      FindConversionImpl(n.id, output_type, result_type, use, truncation,
                         may_have_effect, stack, false, conversions_out, acc);
      stack->pop_back();
      RG_TRACE_IF(trace_this, "[RG] Returned to node "
                                  << current << " (from spontaneous " << n.id
                                  << ")\n");
    }
  }
}

void RepresentationGraph::BuildGraph() {}

void RepresentationGraph::MinimizeGraph() {
  // TODO(nicohartmann@): Minimize graph!
}

bool RepresentationGraph::PrintGraphToDot(const std::string& filename) const {
  std::ofstream stream;
  stream.open(filename, std::ios::out | std::ios::trunc);
  if (!stream.is_open()) {
    RG_TRACE("[RG] Failed to print representation graph to file '"
             << filename << "'" << std::endl);
    return false;
  }

  stream << "digraph RepresentationGraph {\n  node[shape=\"box\"];\n";

  for (const auto& n : nodes_) {
    stream << "  n" << n.id << "[label=\"" << n.id << "\\n"
           << n.representation.type << "\\n"
           << n.representation.representation << "\"];\n";

    for (const auto& t : n.transitions) {
      std::stringstream s;
      bool is_first = true;
      for (const ConversionOperatorDesc* op : t.operators) {
        if (!is_first) s << "\\n";
        s << op->GetName();
        is_first = false;
      }

      stream << "  n" << n.id << " -> n" << t.destination_id << "[label=\""
             << s.str() << "\"];\n";
    }
  }

  stream << "}";

  RG_TRACE("[RG] Representation graph printed to file '" << filename << "'"
                                                         << std::endl);
  return true;
}

}  // namespace compiler
}  // namespace internal
}  // namespace v8
