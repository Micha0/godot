#include "gdlang_bridge.h"

#include "core/io/file_access.h"
#include "core/io/resource_loader.h"
#include "core/object/class_db.h"
#include "core/variant/variant_parser.h"
#include "modules/gdscript/gdscript_analyzer.h"
#include "scene/resources/packed_scene.h"

void GDLangBridge::_bind_methods() {
	ClassDB::bind_method(D_METHOD("analyze_file", "path"), &GDLangBridge::analyze_file);
	ClassDB::bind_method(D_METHOD("analyze_files", "paths"), &GDLangBridge::analyze_files);
	ClassDB::bind_method(D_METHOD("dump_scene", "path"), &GDLangBridge::dump_scene);
}

Dictionary GDLangBridge::_node_span(const GDScriptParser::Node *p_node) {
	Dictionary out;
	if (p_node == nullptr) {
		return out;
	}
	out["start_line"] = p_node->start_line;
	out["start_column"] = p_node->start_column;
	out["end_line"] = p_node->end_line;
	out["end_column"] = p_node->end_column;
	return out;
}

String GDLangBridge::_node_type_name(GDScriptParser::Node::Type p_type) {
	switch (p_type) {
		case GDScriptParser::Node::ANNOTATION: return "annotation";
		case GDScriptParser::Node::ARRAY: return "array";
		case GDScriptParser::Node::ASSERT: return "assert";
		case GDScriptParser::Node::ASSIGNMENT: return "assignment";
		case GDScriptParser::Node::AWAIT: return "await";
		case GDScriptParser::Node::BINARY_OPERATOR: return "binary_operator";
		case GDScriptParser::Node::BREAK: return "break";
		case GDScriptParser::Node::BREAKPOINT: return "breakpoint";
		case GDScriptParser::Node::CALL: return "call";
		case GDScriptParser::Node::CAST: return "cast";
		case GDScriptParser::Node::CLASS: return "class";
		case GDScriptParser::Node::CONSTANT: return "constant";
		case GDScriptParser::Node::CONTINUE: return "continue";
		case GDScriptParser::Node::DICTIONARY: return "dictionary";
		case GDScriptParser::Node::ENUM: return "enum";
		case GDScriptParser::Node::FOR: return "for";
		case GDScriptParser::Node::FUNCTION: return "function";
		case GDScriptParser::Node::GET_NODE: return "get_node";
		case GDScriptParser::Node::IDENTIFIER: return "identifier";
		case GDScriptParser::Node::IF: return "if";
		case GDScriptParser::Node::LAMBDA: return "lambda";
		case GDScriptParser::Node::LITERAL: return "literal";
		case GDScriptParser::Node::MATCH: return "match";
		case GDScriptParser::Node::MATCH_BRANCH: return "match_branch";
		case GDScriptParser::Node::PARAMETER: return "parameter";
		case GDScriptParser::Node::PASS: return "pass";
		case GDScriptParser::Node::PATTERN: return "pattern";
		case GDScriptParser::Node::PRELOAD: return "preload";
		case GDScriptParser::Node::RETURN: return "return";
		case GDScriptParser::Node::SELF: return "self";
		case GDScriptParser::Node::SIGNAL: return "signal";
		case GDScriptParser::Node::SUBSCRIPT: return "subscript";
		case GDScriptParser::Node::SUITE: return "suite";
		case GDScriptParser::Node::TERNARY_OPERATOR: return "ternary_operator";
		case GDScriptParser::Node::TYPE: return "type";
		case GDScriptParser::Node::TYPE_TEST: return "type_test";
		case GDScriptParser::Node::UNARY_OPERATOR: return "unary_operator";
		case GDScriptParser::Node::VARIABLE: return "variable";
		case GDScriptParser::Node::WHILE: return "while";
		case GDScriptParser::Node::NONE: return "none";
	}
	return "unknown";
}

String GDLangBridge::_binary_op_name(GDScriptParser::BinaryOpNode::OpType p_operation) {
	switch (p_operation) {
		case GDScriptParser::BinaryOpNode::OP_ADDITION: return "+";
		case GDScriptParser::BinaryOpNode::OP_SUBTRACTION: return "-";
		case GDScriptParser::BinaryOpNode::OP_MULTIPLICATION: return "*";
		case GDScriptParser::BinaryOpNode::OP_DIVISION: return "/";
		case GDScriptParser::BinaryOpNode::OP_MODULO: return "%";
		case GDScriptParser::BinaryOpNode::OP_POWER: return "**";
		case GDScriptParser::BinaryOpNode::OP_BIT_LEFT_SHIFT: return "<<";
		case GDScriptParser::BinaryOpNode::OP_BIT_RIGHT_SHIFT: return ">>";
		case GDScriptParser::BinaryOpNode::OP_BIT_AND: return "&";
		case GDScriptParser::BinaryOpNode::OP_BIT_OR: return "|";
		case GDScriptParser::BinaryOpNode::OP_BIT_XOR: return "^";
		case GDScriptParser::BinaryOpNode::OP_LOGIC_AND: return "&&";
		case GDScriptParser::BinaryOpNode::OP_LOGIC_OR: return "||";
		case GDScriptParser::BinaryOpNode::OP_CONTENT_TEST: return "in";
		case GDScriptParser::BinaryOpNode::OP_COMP_EQUAL: return "==";
		case GDScriptParser::BinaryOpNode::OP_COMP_NOT_EQUAL: return "!=";
		case GDScriptParser::BinaryOpNode::OP_COMP_LESS: return "<";
		case GDScriptParser::BinaryOpNode::OP_COMP_LESS_EQUAL: return "<=";
		case GDScriptParser::BinaryOpNode::OP_COMP_GREATER: return ">";
		case GDScriptParser::BinaryOpNode::OP_COMP_GREATER_EQUAL: return ">=";
	}
	return "";
}

String GDLangBridge::_assignment_op_name(GDScriptParser::AssignmentNode::Operation p_operation) {
	switch (p_operation) {
		case GDScriptParser::AssignmentNode::OP_NONE: return "=";
		case GDScriptParser::AssignmentNode::OP_ADDITION: return "+=";
		case GDScriptParser::AssignmentNode::OP_SUBTRACTION: return "-=";
		case GDScriptParser::AssignmentNode::OP_MULTIPLICATION: return "*=";
		case GDScriptParser::AssignmentNode::OP_DIVISION: return "/=";
		case GDScriptParser::AssignmentNode::OP_MODULO: return "%=";
		case GDScriptParser::AssignmentNode::OP_POWER: return "**=";
		case GDScriptParser::AssignmentNode::OP_BIT_SHIFT_LEFT: return "<<=";
		case GDScriptParser::AssignmentNode::OP_BIT_SHIFT_RIGHT: return ">>=";
		case GDScriptParser::AssignmentNode::OP_BIT_AND: return "&=";
		case GDScriptParser::AssignmentNode::OP_BIT_OR: return "|=";
		case GDScriptParser::AssignmentNode::OP_BIT_XOR: return "^=";
	}
	return "";
}

String GDLangBridge::_unary_op_name(GDScriptParser::UnaryOpNode::OpType p_operation) {
	switch (p_operation) {
		case GDScriptParser::UnaryOpNode::OP_POSITIVE: return "+";
		case GDScriptParser::UnaryOpNode::OP_NEGATIVE: return "-";
		case GDScriptParser::UnaryOpNode::OP_COMPLEMENT: return "~";
		case GDScriptParser::UnaryOpNode::OP_LOGIC_NOT: return "!";
	}
	return "";
}

String GDLangBridge::_pattern_type_name(GDScriptParser::PatternNode::Type p_type) {
	switch (p_type) {
		case GDScriptParser::PatternNode::PT_LITERAL: return "literal";
		case GDScriptParser::PatternNode::PT_EXPRESSION: return "expression";
		case GDScriptParser::PatternNode::PT_BIND: return "bind";
		case GDScriptParser::PatternNode::PT_ARRAY: return "array";
		case GDScriptParser::PatternNode::PT_DICTIONARY: return "dictionary";
		case GDScriptParser::PatternNode::PT_REST: return "rest";
		case GDScriptParser::PatternNode::PT_WILDCARD: return "wildcard";
	}
	return "unknown";
}

Dictionary GDLangBridge::_datatype_to_dict(const GDScriptParser::DataType &p_type) {
	Dictionary out;
	out["name"] = p_type.to_string();
	out["strict_name"] = p_type.to_string_strict();
	out["hard"] = p_type.is_hard_type();
	out["variant"] = p_type.is_variant();
	out["source"] = int(p_type.type_source);
	out["kind"] = int(p_type.kind);
	out["builtin_type"] = int(p_type.builtin_type);
	out["native_type"] = String(p_type.native_type);
	out["script_path"] = p_type.script_path;
	out["meta_type"] = p_type.is_meta_type;
	out["refcounted"] = !p_type.native_type.is_empty() &&
			(p_type.native_type == SNAME("RefCounted") || ClassDB::is_parent_class(p_type.native_type, SNAME("RefCounted")));
	if (!p_type.native_type.is_empty()) {
		ClassDB::APIType api_type = ClassDB::get_api_type(p_type.native_type);
		out["extension_class"] = api_type == ClassDB::API_EXTENSION || api_type == ClassDB::API_EDITOR_EXTENSION;
	} else {
		out["extension_class"] = false;
	}
	return out;
}

Dictionary GDLangBridge::_expression_to_dict(const GDScriptParser::ExpressionNode *p_expression, const Vector<String> &p_lines) {
	Dictionary out;
	if (p_expression == nullptr) {
		return out;
	}
	out["kind"] = _node_type_name(p_expression->type);
	out["span"] = _node_span(p_expression);
	out["type"] = _datatype_to_dict(p_expression->get_datatype());
	out["line_text"] = _node_text(p_expression, p_lines);

	switch (p_expression->type) {
		case GDScriptParser::Node::IDENTIFIER: {
			const GDScriptParser::IdentifierNode *identifier = static_cast<const GDScriptParser::IdentifierNode *>(p_expression);
			out["name"] = String(identifier->name);
			out["source"] = int(identifier->source);
		} break;
		case GDScriptParser::Node::SELF: {
			out["name"] = "self";
		} break;
		case GDScriptParser::Node::LITERAL: {
			const GDScriptParser::LiteralNode *literal = static_cast<const GDScriptParser::LiteralNode *>(p_expression);
			out["value"] = literal->value;
		} break;
		case GDScriptParser::Node::BINARY_OPERATOR: {
			const GDScriptParser::BinaryOpNode *binary = static_cast<const GDScriptParser::BinaryOpNode *>(p_expression);
			out["operator"] = _binary_op_name(binary->operation);
			out["left"] = _expression_to_dict(binary->left_operand, p_lines);
			out["right"] = _expression_to_dict(binary->right_operand, p_lines);
		} break;
		case GDScriptParser::Node::UNARY_OPERATOR: {
			const GDScriptParser::UnaryOpNode *unary = static_cast<const GDScriptParser::UnaryOpNode *>(p_expression);
			out["operator"] = _unary_op_name(unary->operation);
			out["operand"] = _expression_to_dict(unary->operand, p_lines);
		} break;
		case GDScriptParser::Node::ASSIGNMENT: {
			const GDScriptParser::AssignmentNode *assignment = static_cast<const GDScriptParser::AssignmentNode *>(p_expression);
			out["operator"] = _assignment_op_name(assignment->operation);
			out["assignee"] = _expression_to_dict(assignment->assignee, p_lines);
			out["assigned_value"] = _expression_to_dict(assignment->assigned_value, p_lines);
		} break;
		case GDScriptParser::Node::CALL: {
			const GDScriptParser::CallNode *call = static_cast<const GDScriptParser::CallNode *>(p_expression);
			out["function_name"] = String(call->function_name);
			out["is_super"] = call->is_super;
			out["is_static"] = call->is_static;
			out["callee"] = _expression_to_dict(call->callee, p_lines);
			Array arguments;
			for (int i = 0; i < call->arguments.size(); i++) {
				arguments.push_back(_expression_to_dict(call->arguments[i], p_lines));
			}
			out["arguments"] = arguments;
			Array parameter_types;
			for (int i = 0; i < call->resolved_parameter_types.size(); i++) {
				parameter_types.push_back(_datatype_to_dict(call->resolved_parameter_types[i]));
			}
			out["resolved_parameter_types"] = parameter_types;
		} break;
		case GDScriptParser::Node::SUBSCRIPT: {
			const GDScriptParser::SubscriptNode *subscript = static_cast<const GDScriptParser::SubscriptNode *>(p_expression);
			out["base"] = _expression_to_dict(subscript->base, p_lines);
			out["attribute"] = subscript->is_attribute && subscript->attribute != nullptr ? String(subscript->attribute->name) : String();
			out["index"] = !subscript->is_attribute ? _expression_to_dict(subscript->index, p_lines) : Dictionary();
			out["is_attribute"] = subscript->is_attribute;
		} break;
		case GDScriptParser::Node::CAST: {
			const GDScriptParser::CastNode *cast = static_cast<const GDScriptParser::CastNode *>(p_expression);
			out["operand"] = _expression_to_dict(cast->operand, p_lines);
			out["cast_type"] = cast->cast_type != nullptr ? _datatype_to_dict(cast->cast_type->get_datatype()) : Dictionary();
		} break;
		case GDScriptParser::Node::ARRAY: {
			const GDScriptParser::ArrayNode *array = static_cast<const GDScriptParser::ArrayNode *>(p_expression);
			Array elements;
			for (int i = 0; i < array->elements.size(); i++) {
				elements.push_back(_expression_to_dict(array->elements[i], p_lines));
			}
			out["elements"] = elements;
		} break;
		case GDScriptParser::Node::DICTIONARY: {
			const GDScriptParser::DictionaryNode *dictionary = static_cast<const GDScriptParser::DictionaryNode *>(p_expression);
			Array elements;
			for (int i = 0; i < dictionary->elements.size(); i++) {
				Dictionary pair;
				pair["key"] = _expression_to_dict(dictionary->elements[i].key, p_lines);
				pair["value"] = _expression_to_dict(dictionary->elements[i].value, p_lines);
				elements.push_back(pair);
			}
			out["elements"] = elements;
			out["style"] = int(dictionary->style);
		} break;
		case GDScriptParser::Node::TERNARY_OPERATOR: {
			const GDScriptParser::TernaryOpNode *ternary = static_cast<const GDScriptParser::TernaryOpNode *>(p_expression);
			out["condition"] = _expression_to_dict(ternary->condition, p_lines);
			out["true_expr"] = _expression_to_dict(ternary->true_expr, p_lines);
			out["false_expr"] = _expression_to_dict(ternary->false_expr, p_lines);
		} break;
		case GDScriptParser::Node::TYPE_TEST: {
			const GDScriptParser::TypeTestNode *type_test = static_cast<const GDScriptParser::TypeTestNode *>(p_expression);
			out["operand"] = _expression_to_dict(type_test->operand, p_lines);
			out["test_type"] = _datatype_to_dict(type_test->test_datatype);
		} break;
		case GDScriptParser::Node::GET_NODE: {
			const GDScriptParser::GetNodeNode *get_node = static_cast<const GDScriptParser::GetNodeNode *>(p_expression);
			out["full_path"] = get_node->full_path;
			out["use_dollar"] = get_node->use_dollar;
		} break;
		case GDScriptParser::Node::PRELOAD: {
			const GDScriptParser::PreloadNode *preload = static_cast<const GDScriptParser::PreloadNode *>(p_expression);
			out["path"] = preload->resolved_path;
			out["path_expr"] = _expression_to_dict(preload->path, p_lines);
		} break;
		case GDScriptParser::Node::AWAIT: {
			const GDScriptParser::AwaitNode *await = static_cast<const GDScriptParser::AwaitNode *>(p_expression);
			out["to_await"] = _expression_to_dict(await->to_await, p_lines);
		} break;
		case GDScriptParser::Node::LAMBDA: {
			const GDScriptParser::LambdaNode *lambda = static_cast<const GDScriptParser::LambdaNode *>(p_expression);
			Array captures;
			for (int i = 0; i < lambda->captures.size(); i++) {
				Dictionary capture;
				capture["name"] = String(lambda->captures[i]->name);
				capture["type"] = _datatype_to_dict(lambda->captures[i]->get_datatype());
				captures.push_back(capture);
			}
			out["captures"] = captures;
			out["capture_count"] = lambda->captures.size();
			out["use_self"] = lambda->use_self;
			if (lambda->function != nullptr) {
				Array params;
				for (int i = 0; i < lambda->function->parameters.size(); i++) {
					params.push_back(_parameter_to_dict(lambda->function->parameters[i], p_lines));
				}
				out["parameters"] = params;
				out["return_type"] = _datatype_to_dict(lambda->function->get_datatype());
				out["static"] = lambda->function->is_static;
				out["coroutine"] = lambda->function->is_coroutine;
				out["body"] = _suite_to_array(lambda->function->body, p_lines);
			}
		} break;
		default:
			break;
	}
	return out;
}

Dictionary GDLangBridge::_pattern_to_dict(const GDScriptParser::PatternNode *p_pattern, const Vector<String> &p_lines) {
	Dictionary out;
	if (p_pattern == nullptr) {
		return out;
	}
	out["kind"] = _pattern_type_name(p_pattern->pattern_type);
	out["span"] = _node_span(p_pattern);
	out["line_text"] = _node_text(p_pattern, p_lines);

	switch (p_pattern->pattern_type) {
		case GDScriptParser::PatternNode::PT_LITERAL:
			out["literal"] = _expression_to_dict(p_pattern->literal, p_lines);
			break;
		case GDScriptParser::PatternNode::PT_EXPRESSION:
			out["expression"] = _expression_to_dict(p_pattern->expression, p_lines);
			break;
		case GDScriptParser::PatternNode::PT_BIND:
			out["bind"] = p_pattern->bind != nullptr ? String(p_pattern->bind->name) : String();
			break;
		case GDScriptParser::PatternNode::PT_ARRAY: {
			Array items;
			for (int i = 0; i < p_pattern->array.size(); i++) {
				items.push_back(_pattern_to_dict(p_pattern->array[i], p_lines));
			}
			out["items"] = items;
			out["rest_used"] = p_pattern->rest_used;
		} break;
		case GDScriptParser::PatternNode::PT_DICTIONARY: {
			Array pairs;
			for (int i = 0; i < p_pattern->dictionary.size(); i++) {
				Dictionary pair;
				pair["key"] = _expression_to_dict(p_pattern->dictionary[i].key, p_lines);
				pair["value_pattern"] = _pattern_to_dict(p_pattern->dictionary[i].value_pattern, p_lines);
				pairs.push_back(pair);
			}
			out["pairs"] = pairs;
			out["rest_used"] = p_pattern->rest_used;
		} break;
		case GDScriptParser::PatternNode::PT_REST:
		case GDScriptParser::PatternNode::PT_WILDCARD:
			break;
	}
	return out;
}

Dictionary GDLangBridge::_parameter_to_dict(const GDScriptParser::ParameterNode *p_parameter, const Vector<String> &p_lines) {
	Dictionary out;
	if (p_parameter == nullptr) {
		return out;
	}
	out["name"] = String(p_parameter->identifier->name);
	out["type"] = _datatype_to_dict(p_parameter->get_datatype());
	out["span"] = _node_span(p_parameter);
	out["has_default"] = p_parameter->initializer != nullptr;
	out["default_expr"] = _expression_to_dict(p_parameter->initializer, p_lines);
	return out;
}

Vector<String> GDLangBridge::_split_lines(const String &p_source) {
	Vector<String> lines;
	PackedStringArray split = p_source.split("\n", true);
	for (int i = 0; i < split.size(); i++) {
		lines.push_back(split[i].trim_suffix("\r"));
	}
	return lines;
}

String GDLangBridge::_line_text(const Vector<String> &p_lines, int p_line) {
	if (p_line <= 0 || p_line > p_lines.size()) {
		return String();
	}
	return p_lines[p_line - 1];
}

String GDLangBridge::_node_text(const GDScriptParser::Node *p_node, const Vector<String> &p_lines) {
	if (p_node == nullptr) {
		return String();
	}
	String line = _line_text(p_lines, p_node->start_line);
	if (line.is_empty()) {
		return String();
	}
	if (p_node->start_line == p_node->end_line && p_node->start_column > 0 && p_node->end_column > p_node->start_column) {
		const int start = p_node->start_column - 1;
		const int length = MIN(p_node->end_column - p_node->start_column, line.length() - start);
		if (start >= 0 && length > 0 && start < line.length()) {
			return line.substr(start, length).strip_edges();
		}
	}
	return line.strip_edges();
}

Dictionary GDLangBridge::_statement_to_dict(const GDScriptParser::Node *p_statement, const Vector<String> &p_lines) {
	Dictionary out;
	if (p_statement == nullptr) {
		return out;
	}
	out["kind"] = _node_type_name(p_statement->type);
	out["span"] = _node_span(p_statement);
	out["type"] = _datatype_to_dict(p_statement->get_datatype());
	out["line_text"] = _node_text(p_statement, p_lines);

	switch (p_statement->type) {
		case GDScriptParser::Node::IF: {
			const GDScriptParser::IfNode *if_node = static_cast<const GDScriptParser::IfNode *>(p_statement);
			out["condition"] = _node_span(if_node->condition);
			out["condition_expr"] = _expression_to_dict(if_node->condition, p_lines);
			out["condition_type"] = if_node->condition != nullptr ? _datatype_to_dict(if_node->condition->get_datatype()) : Dictionary();
			out["true_block"] = _suite_to_array(if_node->true_block, p_lines);
			out["false_block"] = _suite_to_array(if_node->false_block, p_lines);
		} break;
		case GDScriptParser::Node::WHILE: {
			const GDScriptParser::WhileNode *while_node = static_cast<const GDScriptParser::WhileNode *>(p_statement);
			out["condition"] = _node_span(while_node->condition);
			out["condition_expr"] = _expression_to_dict(while_node->condition, p_lines);
			out["condition_type"] = while_node->condition != nullptr ? _datatype_to_dict(while_node->condition->get_datatype()) : Dictionary();
			out["loop"] = _suite_to_array(while_node->loop, p_lines);
		} break;
		case GDScriptParser::Node::FOR: {
			const GDScriptParser::ForNode *for_node = static_cast<const GDScriptParser::ForNode *>(p_statement);
			out["iterator"] = for_node->variable != nullptr ? String(for_node->variable->name) : String();
			out["iterator_type"] = for_node->variable != nullptr ? _datatype_to_dict(for_node->variable->get_datatype()) : Dictionary();
			out["list"] = _node_span(for_node->list);
			out["list_expr"] = _expression_to_dict(for_node->list, p_lines);
			out["list_type"] = for_node->list != nullptr ? _datatype_to_dict(for_node->list->get_datatype()) : Dictionary();
			out["loop"] = _suite_to_array(for_node->loop, p_lines);
		} break;
		case GDScriptParser::Node::MATCH: {
			const GDScriptParser::MatchNode *match_node = static_cast<const GDScriptParser::MatchNode *>(p_statement);
			out["test"] = _node_span(match_node->test);
			out["test_expr"] = _expression_to_dict(match_node->test, p_lines);
			out["test_type"] = match_node->test != nullptr ? _datatype_to_dict(match_node->test->get_datatype()) : Dictionary();
			Array branches;
			for (int i = 0; i < match_node->branches.size(); i++) {
				branches.push_back(_statement_to_dict(match_node->branches[i], p_lines));
			}
			out["branches"] = branches;
		} break;
		case GDScriptParser::Node::MATCH_BRANCH: {
			const GDScriptParser::MatchBranchNode *branch_node = static_cast<const GDScriptParser::MatchBranchNode *>(p_statement);
			out["has_wildcard"] = branch_node->has_wildcard;
			Array patterns;
			for (int i = 0; i < branch_node->patterns.size(); i++) {
				patterns.push_back(_pattern_to_dict(branch_node->patterns[i], p_lines));
			}
			out["patterns"] = patterns;
			out["block"] = _suite_to_array(branch_node->block, p_lines);
			out["guard_body"] = _suite_to_array(branch_node->guard_body, p_lines);
		} break;
		case GDScriptParser::Node::VARIABLE: {
			const GDScriptParser::VariableNode *variable = static_cast<const GDScriptParser::VariableNode *>(p_statement);
			out["name"] = variable->identifier != nullptr ? String(variable->identifier->name) : String();
			out["has_initializer"] = variable->initializer != nullptr;
			out["initializer_expr"] = _expression_to_dict(variable->initializer, p_lines);
			out["initializer_type"] = variable->initializer != nullptr ? _datatype_to_dict(variable->initializer->get_datatype()) : Dictionary();
		} break;
		case GDScriptParser::Node::CONSTANT: {
			const GDScriptParser::ConstantNode *constant = static_cast<const GDScriptParser::ConstantNode *>(p_statement);
			out["name"] = constant->identifier != nullptr ? String(constant->identifier->name) : String();
			out["has_initializer"] = constant->initializer != nullptr;
			out["initializer_expr"] = _expression_to_dict(constant->initializer, p_lines);
			out["initializer_type"] = constant->initializer != nullptr ? _datatype_to_dict(constant->initializer->get_datatype()) : Dictionary();
		} break;
		case GDScriptParser::Node::RETURN: {
			const GDScriptParser::ReturnNode *return_node = static_cast<const GDScriptParser::ReturnNode *>(p_statement);
			out["void_return"] = return_node->void_return;
			out["return_value_expr"] = _expression_to_dict(return_node->return_value, p_lines);
			out["return_value_type"] = return_node->return_value != nullptr ? _datatype_to_dict(return_node->return_value->get_datatype()) : Dictionary();
		} break;
		case GDScriptParser::Node::ASSERT: {
			const GDScriptParser::AssertNode *assert_node = static_cast<const GDScriptParser::AssertNode *>(p_statement);
			out["condition_expr"] = _expression_to_dict(assert_node->condition, p_lines);
			out["message_expr"] = _expression_to_dict(assert_node->message, p_lines);
		} break;
		case GDScriptParser::Node::ASSIGNMENT:
		case GDScriptParser::Node::CALL:
		case GDScriptParser::Node::AWAIT: {
			const GDScriptParser::ExpressionNode *expression = static_cast<const GDScriptParser::ExpressionNode *>(p_statement);
			out["expression"] = _expression_to_dict(expression, p_lines);
		} break;
		default:
			break;
	}
	return out;
}

Array GDLangBridge::_suite_to_array(const GDScriptParser::SuiteNode *p_suite, const Vector<String> &p_lines) {
	Array out;
	if (p_suite == nullptr) {
		return out;
	}
	for (int i = 0; i < p_suite->statements.size(); i++) {
		out.push_back(_statement_to_dict(p_suite->statements[i], p_lines));
	}
	return out;
}

Dictionary GDLangBridge::_member_to_dict(const GDScriptParser::ClassNode::Member &p_member, const String &p_path, const Vector<String> &p_lines) {
	Dictionary out;
	out["name"] = p_member.get_name();
	out["member_kind"] = p_member.get_type_name();
	out["type"] = _datatype_to_dict(p_member.get_datatype());
	out["span"] = _node_span(p_member.get_source_node());

	switch (p_member.type) {
		case GDScriptParser::ClassNode::Member::VARIABLE: {
			const GDScriptParser::VariableNode *variable = p_member.variable;
			out["exported"] = variable->exported;
			out["onready"] = variable->onready;
			out["static"] = variable->is_static;
			out["has_initializer"] = variable->initializer != nullptr;
			out["initializer_expr"] = _expression_to_dict(variable->initializer, p_lines);
			out["line_text"] = _line_text(p_lines, variable->start_line).strip_edges();
			// Property accessors. Without these the `set(value):` / `get:` body is
			// invisible to codegen, which then emits a bare field assignment: the
			// property still registers, so writes appear to work while every side
			// effect in the accessor (validation, signals, logging, derived-state
			// updates) silently does not happen.
			switch (variable->property) {
				case GDScriptParser::VariableNode::PROP_INLINE: {
					out["property_style"] = "inline";
					if (variable->setter != nullptr) {
						Dictionary setter;
						setter["body"] = _suite_to_array(variable->setter->body, p_lines);
						setter["parameter"] = variable->setter_parameter != nullptr
								? String(variable->setter_parameter->name)
								: String();
						out["setter"] = setter;
					}
					if (variable->getter != nullptr) {
						Dictionary getter;
						getter["body"] = _suite_to_array(variable->getter->body, p_lines);
						out["getter"] = getter;
					}
				} break;
				case GDScriptParser::VariableNode::PROP_SETGET: {
					// `set = method` / `get = method`: names of existing methods.
					out["property_style"] = "setget";
					if (variable->setter_pointer != nullptr) {
						out["setter_method"] = String(variable->setter_pointer->name);
					}
					if (variable->getter_pointer != nullptr) {
						out["getter_method"] = String(variable->getter_pointer->name);
					}
				} break;
				default:
					out["property_style"] = "none";
					break;
			}
		} break;
		case GDScriptParser::ClassNode::Member::CONSTANT: {
			const GDScriptParser::ConstantNode *constant = p_member.constant;
			out["has_initializer"] = constant->initializer != nullptr;
			out["initializer_expr"] = _expression_to_dict(constant->initializer, p_lines);
			out["line_text"] = _line_text(p_lines, constant->start_line).strip_edges();
		} break;
		case GDScriptParser::ClassNode::Member::ENUM: {
			Array values;
			for (int i = 0; i < p_member.m_enum->values.size(); i++) {
				Dictionary value;
				value["name"] = String(p_member.m_enum->values[i].identifier->name);
				value["value"] = p_member.m_enum->values[i].value;
				values.push_back(value);
			}
			out["values"] = values;
		} break;
		case GDScriptParser::ClassNode::Member::ENUM_VALUE: {
			out["value"] = p_member.enum_value.value;
		} break;
		case GDScriptParser::ClassNode::Member::SIGNAL: {
			const GDScriptParser::SignalNode *signal = p_member.signal;
			Array params;
			for (int i = 0; i < signal->parameters.size(); i++) {
				params.push_back(_parameter_to_dict(signal->parameters[i], p_lines));
			}
			out["parameters"] = params;
		} break;
		case GDScriptParser::ClassNode::Member::FUNCTION: {
			const GDScriptParser::FunctionNode *function = p_member.function;
			Array params;
			for (int i = 0; i < function->parameters.size(); i++) {
				params.push_back(_parameter_to_dict(function->parameters[i], p_lines));
			}
			out["parameters"] = params;
			out["return_type"] = _datatype_to_dict(function->get_datatype());
			out["static"] = function->is_static;
			out["coroutine"] = function->is_coroutine;
			out["body"] = _suite_to_array(function->body, p_lines);
			out["line_text"] = _line_text(p_lines, function->start_line).strip_edges();
		} break;
		case GDScriptParser::ClassNode::Member::CLASS: {
			// Nested `class Inner:` declarations. Without this the member arrived
			// as a bare name and codegen had no body to generate, so `Inner.new()`
			// silently lowered to an instantiation of the enclosing class.
			out["class"] = _class_to_dict(p_member.m_class, p_path, p_lines);
		} break;
		default:
			break;
	}

	return out;
}

Dictionary GDLangBridge::_class_to_dict(const GDScriptParser::ClassNode *p_class, const String &p_path, const Vector<String> &p_lines) {
	Dictionary out;
	out["path"] = p_path;
	out["name"] = p_class->identifier != nullptr ? String(p_class->identifier->name) : String();
	out["global_name"] = String(p_class->get_global_name());
	out["fqcn"] = p_class->fqcn;
	out["span"] = _node_span(p_class);
	out["base_type"] = _datatype_to_dict(p_class->base_type);
	out["extends_path"] = p_class->extends_path;

	Array members;
	for (int i = 0; i < p_class->members.size(); i++) {
		members.push_back(_member_to_dict(p_class->members[i], p_path, p_lines));
	}
	out["members"] = members;
	return out;
}

Dictionary GDLangBridge::analyze_file(const String &p_path) {
	Dictionary out;
	out["path"] = p_path;

	Error err;
	Ref<FileAccess> file = FileAccess::open(p_path, FileAccess::READ, &err);
	if (err != OK || file.is_null()) {
		out["ok"] = false;
		out["error"] = vformat("Unable to read %s", p_path);
		return out;
	}

	String source = file->get_as_text();
	GDScriptParser parser;
	Error parse_err = parser.parse(source, p_path, false, true);
	if (parse_err != OK) {
		Array errors;
		const List<GDScriptParser::ParserError> &parser_errors = parser.get_errors();
		for (const GDScriptParser::ParserError &parser_error : parser_errors) {
			Dictionary item;
			item["message"] = parser_error.message;
			item["start_line"] = parser_error.start_line;
			item["start_column"] = parser_error.start_column;
			item["end_line"] = parser_error.end_line;
			item["end_column"] = parser_error.end_column;
			errors.push_back(item);
		}
		out["ok"] = false;
		out["stage"] = "parse";
		out["errors"] = errors;
		return out;
	}

	GDScriptAnalyzer analyzer(&parser);
	Error analyze_err = analyzer.analyze();
	if (analyze_err != OK) {
		Array errors;
		const List<GDScriptParser::ParserError> &parser_errors = parser.get_errors();
		for (const GDScriptParser::ParserError &parser_error : parser_errors) {
			Dictionary item;
			item["message"] = parser_error.message;
			item["start_line"] = parser_error.start_line;
			item["start_column"] = parser_error.start_column;
			item["end_line"] = parser_error.end_line;
			item["end_column"] = parser_error.end_column;
			errors.push_back(item);
		}
		out["ok"] = false;
		out["stage"] = "analyze";
		out["error"] = "GDScriptAnalyzer::analyze() failed";
		out["error_code"] = int(analyze_err);
		out["errors"] = errors;
		return out;
	}

	out["ok"] = true;
	out["class"] = _class_to_dict(parser.get_tree(), p_path, _split_lines(source));
	return out;
}

Array GDLangBridge::analyze_files(const PackedStringArray &p_paths) {
	Array out;
	for (int i = 0; i < p_paths.size(); i++) {
		out.push_back(analyze_file(p_paths[i]));
	}
	return out;
}

Dictionary GDLangBridge::_encode_scene_value(const Variant &p_value, int p_depth) {
	Dictionary out;
	out["type"] = Variant::get_type_name(p_value.get_type());
	if (p_depth > 16) {
		out["kind"] = "depth_limit";
		return out;
	}
	Ref<Resource> resource = p_value;
	if (resource.is_valid()) {
		const String resource_path = resource->get_path();
		out["class"] = resource->get_class();
		out["path"] = resource_path;
		if (!resource_path.is_empty() && !resource_path.contains("::")) {
			out["kind"] = "external_resource";
			return out;
		}
		out["kind"] = "embedded_resource";
		Dictionary properties;
		List<PropertyInfo> property_list;
		resource->get_property_list(&property_list);
		for (const PropertyInfo &info : property_list) {
			if (!(info.usage & PROPERTY_USAGE_STORAGE)) {
				continue;
			}
			properties[info.name] = _encode_scene_value(resource->get(info.name), p_depth + 1);
		}
		out["properties"] = properties;
		return out;
	}
	if (p_value.get_type() == Variant::ARRAY) {
		Array source = p_value;
		Array encoded;
		for (int i = 0; i < source.size(); i++) {
			encoded.push_back(_encode_scene_value(source[i], p_depth + 1));
		}
		out["kind"] = "array";
		out["elements"] = encoded;
		if (source.is_typed()) {
			out["element_type"] = Variant::get_type_name((Variant::Type)source.get_typed_builtin());
			out["element_class"] = source.get_typed_class_name();
		}
		return out;
	}
	if (p_value.get_type() == Variant::DICTIONARY) {
		Dictionary source = p_value;
		Array keys;
		Array values;
		for (const Variant *key = source.next(nullptr); key != nullptr; key = source.next(key)) {
			keys.push_back(_encode_scene_value(*key, p_depth + 1));
			values.push_back(_encode_scene_value(source[*key], p_depth + 1));
		}
		out["kind"] = "dictionary";
		out["keys"] = keys;
		out["values"] = values;
		return out;
	}
	out["kind"] = "value";
	String repr;
	VariantWriter::write_to_string(p_value, repr);
	out["repr"] = repr;
	switch (p_value.get_type()) {
		case Variant::STRING:
		case Variant::STRING_NAME:
		case Variant::NODE_PATH:
			out["text"] = String(p_value);
			break;
		default:
			break;
	}
	return out;
}

Dictionary GDLangBridge::dump_scene(const String &p_path) {
	Dictionary out;
	out["path"] = p_path;
	Ref<PackedScene> scene = ResourceLoader::load(p_path, "PackedScene");
	if (scene.is_null()) {
		out["ok"] = false;
		out["error"] = "unable to load scene as PackedScene";
		return out;
	}
	Ref<SceneState> state = scene->get_state();
	if (state.is_null()) {
		out["ok"] = false;
		out["error"] = "scene has no SceneState";
		return out;
	}

	out["has_base_scene"] = state->get_base_scene_state().is_valid();

	Array nodes;
	for (int i = 0; i < state->get_node_count(); i++) {
		Dictionary node;
		node["name"] = String(state->get_node_name(i));
		node["type"] = String(state->get_node_type(i));
		node["path"] = String(state->get_node_path(i));
		node["parent_path"] = String(state->get_node_path(i, true));
		node["owner_path"] = String(state->get_node_owner_path(i));
		node["index"] = state->get_node_index(i);
		node["instance_placeholder"] = state->is_node_instance_placeholder(i);
		if (state->is_node_instance_placeholder(i)) {
			node["instance"] = state->get_node_instance_placeholder(i);
		} else {
			Ref<PackedScene> instance = state->get_node_instance(i);
			node["instance"] = instance.is_valid() ? instance->get_path() : String();
		}
		Array groups;
		for (const StringName &group : state->get_node_groups(i)) {
			groups.push_back(String(group));
		}
		node["groups"] = groups;
		Array deferred;
		for (const String &deferred_name : state->get_node_deferred_nodepath_properties(i)) {
			deferred.push_back(deferred_name);
		}
		node["deferred_nodepath_properties"] = deferred;
		Array properties;
		for (int j = 0; j < state->get_node_property_count(i); j++) {
			Dictionary property;
			property["name"] = String(state->get_node_property_name(i, j));
			property["value"] = _encode_scene_value(state->get_node_property_value(i, j), 0);
			properties.push_back(property);
		}
		node["properties"] = properties;
		nodes.push_back(node);
	}
	out["nodes"] = nodes;

	Array connection_list;
	for (int i = 0; i < state->get_connection_count(); i++) {
		Dictionary connection;
		connection["source"] = String(state->get_connection_source(i));
		connection["signal"] = String(state->get_connection_signal(i));
		connection["target"] = String(state->get_connection_target(i));
		connection["method"] = String(state->get_connection_method(i));
		connection["flags"] = state->get_connection_flags(i);
		connection["unbinds"] = state->get_connection_unbinds(i);
		Array binds;
		Array raw_binds = state->get_connection_binds(i);
		for (int j = 0; j < raw_binds.size(); j++) {
			binds.push_back(_encode_scene_value(raw_binds[j], 0));
		}
		connection["binds"] = binds;
		connection_list.push_back(connection);
	}
	out["connections"] = connection_list;

	Array editable_instances;
	for (const NodePath &editable : state->get_editable_instances()) {
		editable_instances.push_back(String(editable));
	}
	out["editable_instances"] = editable_instances;

	out["ok"] = true;
	return out;
}
