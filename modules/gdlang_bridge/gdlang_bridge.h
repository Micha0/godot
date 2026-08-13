#pragma once

#include "core/object/object.h"
#include "core/variant/array.h"
#include "core/variant/dictionary.h"
#include "modules/gdscript/gdscript_parser.h"

class GDLangBridge : public Object {
	GDCLASS(GDLangBridge, Object)

	static Dictionary _node_span(const GDScriptParser::Node *p_node);
	static String _node_type_name(GDScriptParser::Node::Type p_type);
	static String _binary_op_name(GDScriptParser::BinaryOpNode::OpType p_operation);
	static String _assignment_op_name(GDScriptParser::AssignmentNode::Operation p_operation);
	static String _unary_op_name(GDScriptParser::UnaryOpNode::OpType p_operation);
	static String _pattern_type_name(GDScriptParser::PatternNode::Type p_type);
	static Dictionary _datatype_to_dict(const GDScriptParser::DataType &p_type);
	static Dictionary _expression_to_dict(const GDScriptParser::ExpressionNode *p_expression, const Vector<String> &p_lines);
	static Dictionary _pattern_to_dict(const GDScriptParser::PatternNode *p_pattern, const Vector<String> &p_lines);
	static Dictionary _parameter_to_dict(const GDScriptParser::ParameterNode *p_parameter, const Vector<String> &p_lines);
	static Dictionary _statement_to_dict(const GDScriptParser::Node *p_statement, const Vector<String> &p_lines);
	static Array _suite_to_array(const GDScriptParser::SuiteNode *p_suite, const Vector<String> &p_lines);
	static Dictionary _member_to_dict(const GDScriptParser::ClassNode::Member &p_member, const String &p_path, const Vector<String> &p_lines);
	static Dictionary _class_to_dict(const GDScriptParser::ClassNode *p_class, const String &p_path, const Vector<String> &p_lines);
	static Vector<String> _split_lines(const String &p_source);
	static String _line_text(const Vector<String> &p_lines, int p_line);
	static String _node_text(const GDScriptParser::Node *p_node, const Vector<String> &p_lines);

protected:
	static void _bind_methods();

public:
	Dictionary analyze_file(const String &p_path);
	Array analyze_files(const PackedStringArray &p_paths);
	Dictionary dump_scene(const String &p_path);

private:
	static Dictionary _encode_scene_value(const Variant &p_value, int p_depth);
};
